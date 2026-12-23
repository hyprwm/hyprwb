#pragma once

#include "../common/Reminders.hpp"
#include "Time.hpp"

#include <chrono>
#include <optional>

/*
    Counts the time in use since the last break, and says when it's time for another.

    A break is being idle for its duration. Being away pauses the counting, but isn't a break
    until it's been long enough. When it reminds, it counts from the start again, so it reminds
    every interval until there's a break.
*/
class CReminder {
  public:
    CReminder(const SReminderSettings& settings, SteadyTime now);

    const SReminderSettings& settings() const;
    // counts from the start
    void setSettings(const SReminderSettings& settings, SteadyTime now);

    // idle for as long as a break is
    void onBreakStarted(SteadyTime now);
    void onBreakEnded(SteadyTime now);

    // idle, but maybe not long enough for a break
    void onAway(SteadyTime now);
    void onReturned(SteadyTime now);

    // was suspended this long, a long enough suspend is a break
    void onSuspended(std::chrono::seconds time, SteadyTime now);

    bool due(SteadyTime now) const;
    void reminded(SteadyTime now);
    // reminds again in this long
    void snooze(std::chrono::seconds time, SteadyTime now);

    // nothing if it's off, or not counting right now
    std::optional<std::chrono::seconds> nextIn(SteadyTime now) const;

  private:
    bool                 counting() const;
    std::chrono::seconds used(SteadyTime now) const;
    // keeps what's used, and starts or stops the clock
    void              pause(SteadyTime now);
    void              resume(SteadyTime now);
    void              restart(std::chrono::seconds used, SteadyTime now);

    SReminderSettings m_settings;

    // before m_since
    std::chrono::seconds      m_used{0};
    std::optional<SteadyTime> m_since;

    bool                      m_onBreak = false;
    bool                      m_away    = false;
};
