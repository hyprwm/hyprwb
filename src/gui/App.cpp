#include "App.hpp"
#include "Client.hpp"
#include "ui/RemindersPage.hpp"
#include "ui/Wellbeing.hpp"

#include "../common/Logger.hpp"
#include "../common/Paths.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/core/Timer.hpp>

using namespace Hyprtoolkit;
using namespace std::chrono_literals;

// today goes on while it's open
constexpr auto REFRESH_INTERVAL = 30s;

CApp::CApp(eView view) : m_view(view) {
    ;
}

CApp::~CApp() = default;

int CApp::run() {
    auto data           = IBackend::SBackendCreationData();
    data.pLogConnection = makeShared<Hyprutils::CLI::CLoggerConnection>(*g_logger);
    data.pLogConnection->setName("hyprtoolkit");

    m_backend = IBackend::createWithData(data);
    if (!m_backend) {
        g_logger->log(LOG_CRIT, "Couldn't create a backend");
        return 1;
    }

    m_client = makeUnique<CClient>();
    m_window = makeUnique<CWellbeing>(m_backend, m_view);

    m_listeners.closed       = m_window->m_events.closed.listen([this] { quit(0); });
    m_listeners.rangeChanged = m_window->m_events.rangeChanged.listen([this] { refresh(); });

    const auto& REMINDERS       = m_window->reminders();
    m_listeners.reminderChanged = REMINDERS->m_events.changed.listen([this](eReminderKind kind, const SReminderSettings& settings) { m_client->setReminder(kind, settings); });
    m_listeners.reminderTest    = REMINDERS->m_events.test.listen([this](eReminderKind kind) { m_client->testReminder(kind); });
    m_listeners.volume          = REMINDERS->m_events.volume.listen([this](uint32_t volume) { m_client->setVolume(volume); });

    if (!m_window->open()) {
        g_logger->log(LOG_CRIT, "Couldn't open a window");
        return 1;
    }

    refresh();
    m_refreshTimer = m_backend->addRepeatingTimer(REFRESH_INTERVAL, [this] {
        refresh();
        m_window->reminders()->tick();
    });

    m_backend->enterLoop();

    return m_exitCode;
}

void CApp::connect() {
    const auto PATH = Paths::socket();

    if (!PATH || !m_client->connect(*PATH)) {
        m_window->setConnected(false);
        return;
    }

    m_clientFd = m_client->fd();
    m_backend->addFd(m_clientFd, [this] {
        if (!m_client->dispatch())
            disconnected();
    });

    m_client->watchReminders([this](eReminderKind kind, const SReminderState& state) { m_window->reminders()->setReminder(kind, state); },
                             [this](std::vector<std::string>&& warnings) { m_window->reminders()->setWarnings(std::move(warnings)); },
                             [this](uint32_t volume) { m_window->reminders()->setVolume(volume); });

    m_window->setConnected(true);
}

void CApp::disconnected() {
    g_logger->log(LOG_WARN, "hyprwbd is gone");

    m_backend->removeFd(m_clientFd);
    m_clientFd = -1;

    m_window->setConnected(false);
}

void CApp::refresh() {
    if (!m_client->connected())
        connect();

    if (!m_client->connected())
        return;

    const auto RANGE = m_window->range();

    m_client->getUsage(RANGE.first, RANGE.second, [this, RANGE](UsageDays&& days) {
        // it's been moved on from
        if (m_window->range() != RANGE)
            return;

        m_window->setUsage(std::move(days));
    });
}

void CApp::quit(int exitCode) {
    m_exitCode = exitCode;

    // not from a handler, whatever is calling us might get destroyed
    m_backend->addIdle([this] {
        m_refreshTimer->cancel();

        if (m_clientFd >= 0)
            m_backend->removeFd(m_clientFd);

        m_client.reset();
        m_window.reset();
        m_backend->destroy();
    });
}
