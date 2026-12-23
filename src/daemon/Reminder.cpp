#include "Reminder.hpp"

#include <algorithm>

using namespace std::chrono;

CReminder::CReminder(const SReminderSettings& settings, SteadyTime now) : m_settings(settings), m_since(now) {
    ;
}

const SReminderSettings& CReminder::settings() const {
    return m_settings;
}

void CReminder::setSettings(const SReminderSettings& settings, SteadyTime now) {
    m_settings = settings;
    restart(seconds{0}, now);
}

bool CReminder::counting() const {
    return !m_onBreak && !m_away;
}

seconds CReminder::used(SteadyTime now) const {
    return m_used + (m_since ? std::max(seconds{0}, now - *m_since) : seconds{0});
}

void CReminder::pause(SteadyTime now) {
    m_used  = used(now);
    m_since = std::nullopt;
}

void CReminder::resume(SteadyTime now) {
    if (counting() && !m_since)
        m_since = now;
}

void CReminder::restart(seconds used, SteadyTime now) {
    m_used  = used;
    m_since = counting() ? std::optional{now} : std::nullopt;
}

void CReminder::onBreakStarted(SteadyTime now) {
    m_onBreak = true;
    restart(seconds{0}, now);
}

void CReminder::onBreakEnded(SteadyTime now) {
    m_onBreak = false;
    resume(now);
}

void CReminder::onAway(SteadyTime now) {
    pause(now);
    m_away = true;
}

void CReminder::onReturned(SteadyTime now) {
    m_away = false;
    resume(now);
}

void CReminder::onSuspended(seconds time, SteadyTime now) {
    if (time >= m_settings.duration)
        restart(seconds{0}, now);
}

bool CReminder::due(SteadyTime now) const {
    return m_settings.enabled && counting() && used(now) >= m_settings.interval;
}

void CReminder::reminded(SteadyTime now) {
    restart(seconds{0}, now);
}

void CReminder::snooze(seconds time, SteadyTime now) {
    restart(m_settings.interval - std::min(time, m_settings.interval), now);
}

std::optional<seconds> CReminder::nextIn(SteadyTime now) const {
    if (!m_settings.enabled || !counting())
        return std::nullopt;

    return std::max(seconds{0}, m_settings.interval - used(now));
}
