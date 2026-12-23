#include "Reminders.hpp"
#include "Reminder.hpp"
#include "Settings.hpp"

#include "../common/Logger.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/core/Timer.hpp>

using namespace Hyprtoolkit;
using namespace std::chrono_literals;

// how late it can be
constexpr auto    CHECK_INTERVAL = 15s;

static SteadyTime now() {
    return SNow::current().steady;
}

CReminders::CReminders(const SP<IBackend>& backend, UP<CSettings>&& settings) : m_backend(backend), m_settings(std::move(settings)) {
    for (const auto KIND : REMINDER_KINDS) {
        m_kinds[KIND].reminder = makeUnique<CReminder>(m_settings->reminder(KIND), now());
        watchBreaks(KIND);
    }

    m_timer = backend->addRepeatingTimer(CHECK_INTERVAL, [this] { check(); });
}

CReminders::~CReminders() {
    m_timer->cancel();
}

const SReminderSettings& CReminders::settings(eReminderKind kind) const {
    return m_kinds[kind].reminder->settings();
}

bool CReminders::setSettings(eReminderKind kind, const SReminderSettings& settings) {
    if (!m_settings->setReminder(kind, settings))
        return false;

    m_kinds[kind].reminder->setSettings(settings, now());
    watchBreaks(kind);

    m_events.changed.emit(kind);
    return true;
}

uint32_t CReminders::volume() const {
    return m_settings->volume();
}

bool CReminders::setVolume(uint32_t volume) {
    if (!m_settings->setVolume(volume))
        return false;

    m_events.volumeChanged.emit();
    return true;
}

std::optional<std::chrono::seconds> CReminders::nextIn(eReminderKind kind) const {
    return m_kinds[kind].reminder->nextIn(now());
}

void CReminders::snooze(eReminderKind kind) {
    m_kinds[kind].reminder->snooze(Reminders::snooze(kind), now());
    m_events.changed.emit(kind);
}

void CReminders::onAway() {
    for (const auto KIND : REMINDER_KINDS) {
        m_kinds[KIND].reminder->onAway(now());
        m_events.changed.emit(KIND);
    }
}

void CReminders::onReturned() {
    for (const auto KIND : REMINDER_KINDS) {
        m_kinds[KIND].reminder->onReturned(now());
        m_events.changed.emit(KIND);
    }
}

void CReminders::onSuspended(std::chrono::seconds time) {
    for (const auto KIND : REMINDER_KINDS) {
        m_kinds[KIND].reminder->onSuspended(time, now());
        m_events.changed.emit(KIND);
    }
}

void CReminders::watchBreaks(eReminderKind kind) {
    auto& entry = m_kinds[kind];
    entry.breaks.reset();

    const auto& SETTINGS = entry.reminder->settings();
    if (!SETTINGS.enabled)
        return;

    const auto BACKEND = m_backend.lock();
    auto       idle    = BACKEND->createIdleNotification(SETTINGS.duration);
    if (!idle) {
        g_logger->log(LOG_WARN, "The compositor can't tell when you're idle, {} reminders won't know about breaks", Reminders::name(kind));
        return;
    }

    entry.breaks = *idle;

    entry.breaks->m_events.idled.listenStatic([this, kind] {
        g_logger->log(LOG_DEBUG, "Took a {} break", Reminders::name(kind));
        m_kinds[kind].reminder->onBreakStarted(now());
        m_events.changed.emit(kind);
    });

    entry.breaks->m_events.resumed.listenStatic([this, kind] {
        m_kinds[kind].reminder->onBreakEnded(now());
        m_events.changed.emit(kind);
    });
}

void CReminders::check() {
    const auto NOW = now();

    for (const auto KIND : REMINDER_KINDS) {
        auto& reminder = *m_kinds[KIND].reminder;
        if (!reminder.due(NOW))
            continue;

        g_logger->log(LOG_DEBUG, "Time for a {} reminder", Reminders::name(KIND));

        reminder.reminded(NOW);
        m_events.remind.emit(KIND);
        m_events.changed.emit(KIND);
    }
}
