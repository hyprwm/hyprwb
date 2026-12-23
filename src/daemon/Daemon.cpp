#include "Daemon.hpp"
#include "Focus.hpp"
#include "Notifier.hpp"
#include "Reminders.hpp"
#include "Server.hpp"
#include "Settings.hpp"
#include "Sound.hpp"
#include "Storage.hpp"
#include "Tracker.hpp"

#include "../common/Logger.hpp"
#include "../common/Paths.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/core/Timer.hpp>

#include <algorithm>
#include <csignal>
#include <sys/signalfd.h>
#include <unistd.h>

using namespace Hyprtoolkit;
using namespace std::chrono_literals;

// counting is cheap, this only bounds how late hours and suspends are noticed
constexpr auto MARK_INTERVAL = 1min;
// what's lost on a crash
constexpr auto FLUSH_INTERVAL = 3min;

CDaemon::CDaemon(SOptions&& options) : m_options(std::move(options)) {
    ;
}

CDaemon::~CDaemon() = default;

int CDaemon::run() {
    // before the backend, its threads have to block them too
    if (!blockSignals()) {
        g_logger->log(LOG_CRIT, "Couldn't listen for signals");
        return 1;
    }

    m_storage = makeUnique<CStorage>(m_options.store);
    if (!m_storage->good()) {
        g_logger->log(LOG_CRIT, "Couldn't read the usage from {}", m_options.store.string());
        return 1;
    }

    m_storage->prune();

    auto data           = IBackend::SBackendCreationData();
    data.pLogConnection = makeShared<Hyprutils::CLI::CLoggerConnection>(*g_logger);
    data.pLogConnection->setName("hyprtoolkit");

    m_backend = IBackend::createWithData(data);
    if (!m_backend) {
        g_logger->log(LOG_CRIT, "Couldn't create a backend");
        return 1;
    }

    watchSignals();
    m_tracker = makeUnique<CTracker>(std::chrono::current_zone(), m_options.idleTimeout, SNow::current());

    remind();
    watchIdle();
    watchFocus();
    serve();

    m_lastMark   = SNow::current();
    m_markTimer  = m_backend->addRepeatingTimer(MARK_INTERVAL, [this] { mark(); });
    m_flushTimer = m_backend->addRepeatingTimer(FLUSH_INTERVAL, [this] {
        m_tracker->mark(SNow::current());
        flush();
    });

    m_backend->enterLoop();

    // the user was here until the end, e.g. logging out
    m_tracker->markAll(SNow::current());
    flush();

    return 0;
}

void CDaemon::flush() {
    // a bad store takes nothing anymore, keep it in memory at least
    if (!m_storage->good())
        return;

    if (!m_storage->add(m_tracker->takePending()))
        g_logger->log(LOG_ERR, "Couldn't save the usage, it won't be saved anymore until restarted");
}

void CDaemon::serve() {
    const auto SOCKET_PATH = Paths::socket();
    if (!SOCKET_PATH) {
        g_logger->log(LOG_ERR, "XDG_RUNTIME_DIR isn't set, hyprwb won't be able to show anything");
        return;
    }

    m_server =
        makeUnique<CServer>(*SOCKET_PATH,
                            CServer::SHandlers{
                                .usage    = [this](const auto& from, const auto& to) { return usage(from, to); },
                                .reminder = [this](eReminderKind kind) { return SReminderState{.settings = m_reminders->settings(kind), .nextIn = m_reminders->nextIn(kind)}; },
                                .setReminder =
                                    [this](eReminderKind kind, const SReminderSettings& settings) {
                                        if (!m_reminders->setSettings(kind, settings))
                                            return false;

                                        // e.g. a sound that can't be played
                                        m_server->warningsChanged();
                                        return true;
                                    },
                                .testReminder = [this](eReminderKind kind) { showReminder(kind); },
                                .volume       = [this] { return m_reminders->volume(); },
                                .setVolume =
                                    [this](uint32_t volume) {
                                        if (!m_reminders->setVolume(volume))
                                            return false;

                                        // to hear what it's like
                                        m_sound->play(volume);
                                        return true;
                                    },
                                .warnings = [this] { return warnings(); },
                            });
    if (!m_server->good()) {
        m_server.reset();
        return;
    }

    m_backend->addFd(m_server->fd(), [this] { m_server->dispatch(); });
}

UsageDays CDaemon::usage(const std::chrono::year_month_day& from, const std::chrono::year_month_day& to) const {
    auto days = m_storage->range(from, to);

    // with what's not saved yet
    for (const auto& [date, day] : m_tracker->snapshot(SNow::current())) {
        if (date < from || date > to)
            continue;

        days[date].merge(day);
    }

    std::erase_if(days, [](const auto& day) { return day.second.empty(); });
    return days;
}

void CDaemon::watchIdle() {
    auto idle = m_backend->createIdleNotification(m_options.idleTimeout);
    if (!idle) {
        g_logger->log(LOG_WARN, "The compositor can't tell when you're idle, all screen time will be active");
        return;
    }

    m_idle = *idle;

    m_idle->m_events.idled.listenStatic([this] {
        g_logger->log(LOG_DEBUG, "Away");
        m_tracker->onIdled(SNow::current());
        m_reminders->onAway();
    });

    m_idle->m_events.resumed.listenStatic([this] {
        g_logger->log(LOG_DEBUG, "Back");
        m_tracker->onResumed(SNow::current());
        m_reminders->onReturned();
    });
}

void CDaemon::remind() {
    auto settings = makeUnique<CSettings>(m_options.settings);
    if (!settings->good())
        g_logger->log(LOG_ERR, "Couldn't read the settings from {}, they won't be saved", m_options.settings.string());

    m_reminders = makeUnique<CReminders>(m_backend, std::move(settings));
    m_notifier  = makeUnique<CNotifier>(m_backend);
    m_sound     = makeUnique<CSound>();

    m_reminders->m_events.remind.listenStatic([this](eReminderKind kind) { showReminder(kind); });
    m_reminders->m_events.changed.listenStatic([this](eReminderKind kind) {
        if (m_server)
            m_server->reminderChanged(kind);
    });

    m_reminders->m_events.volumeChanged.listenStatic([this] {
        if (m_server)
            m_server->volumeChanged();
    });
}

std::vector<std::string> CDaemon::warnings() const {
    std::vector<std::string> out;

    if (!m_notifier->available())
        out.emplace_back("notify-send isn't installed, so reminders can't be shown.");

    const auto SOUNDS = std::ranges::any_of(REMINDER_KINDS, [this](eReminderKind kind) { return m_reminders->settings(kind).sound; });
    if (SOUNDS && !m_sound->available())
        out.emplace_back("There's no pw-play or paplay, or no freedesktop sound theme, so sounds can't be played.");

    return out;
}

void CDaemon::showReminder(eReminderKind kind) {
    const auto& SETTINGS = m_reminders->settings(kind);

    m_notifier->notify(kind, SETTINGS, [this, kind] {
        g_logger->log(LOG_DEBUG, "Snoozed the {} reminder", Reminders::name(kind));
        m_reminders->snooze(kind);
    });

    if (SETTINGS.sound)
        m_sound->play(m_reminders->volume());
}

void CDaemon::mark() {
    const auto NOW = SNow::current();

    // the timers don't go on while suspended, so it's seen here first
    if (const auto SUSPENDED = NOW.suspendedSince(m_lastMark); SUSPENDED > MARK_INTERVAL)
        m_reminders->onSuspended(SUSPENDED);

    m_lastMark = NOW;
    m_tracker->mark(NOW);
}

void CDaemon::watchFocus() {
    m_focus = makeUnique<CFocus>(m_backend);
    if (!m_focus->good()) {
        g_logger->log(LOG_WARN, "The compositor can't tell which app you're using, apps won't be counted");
        m_focus.reset();
        return;
    }

    m_tracker->onAppChanged(SNow::current(), m_focus->appId());
    m_focus->m_events.changed.listenStatic([this](const std::string& appId) { m_tracker->onAppChanged(SNow::current(), appId); });
}

bool CDaemon::blockSignals() {
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGTERM);
    sigaddset(&mask, SIGINT);

    if (sigprocmask(SIG_BLOCK, &mask, nullptr) != 0)
        return false;

    m_signalFd = Hyprutils::OS::CFileDescriptor{signalfd(-1, &mask, SFD_CLOEXEC | SFD_NONBLOCK)};
    return m_signalFd.isValid();
}

void CDaemon::watchSignals() {
    m_backend->addFd(m_signalFd.get(), [this] {
        signalfd_siginfo info = {};
        while (read(m_signalFd.get(), &info, sizeof(info)) == sizeof(info)) {
            ;
        }

        g_logger->log(LOG_DEBUG, "Got signal {}, quitting", info.ssi_signo);
        quit();
    });
}

void CDaemon::quit() {
    // not from a handler, whatever is calling us might get destroyed
    m_backend->addIdle([this] {
        m_markTimer->cancel();
        m_flushTimer->cancel();
        m_idle.reset();
        m_focus.reset();
        m_notifier.reset();
        m_reminders.reset();

        if (m_server) {
            m_backend->removeFd(m_server->fd());
            m_server.reset();
        }

        m_backend->removeFd(m_signalFd.get());
        m_backend->destroy();
    });
}
