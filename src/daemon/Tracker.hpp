#pragma once

#include "../common/Usage.hpp"

#include <chrono>

using SteadyTime = std::chrono::time_point<std::chrono::steady_clock, std::chrono::seconds>;
using WallTime   = std::chrono::sys_seconds;

struct SNow {
    // doesn't go on while suspended
    SteadyTime  steady;
    WallTime    wall;

    static SNow current();
};

/*
    Counts screen time, split into active and idle, into local hours.

    The idle notification fires after the user hasn't done anything for the timeout, which makes it
    the last timeout of being active idle time. Until then it's unknown, so only the time from before
    the last timeout is counted, the rest is tentative. When away, nothing is counted.
*/
class CTracker {
  public:
    CTracker(const std::chrono::time_zone* zone, std::chrono::seconds idleTimeout, const SNow& now);

    // count everything that's not tentative anymore
    void mark(const SNow& now);

    void onIdled(const SNow& now);
    void onResumed(const SNow& now);

    // count the tentative time as active too, e.g. when quitting
    void markAll(const SNow& now);

    // the time counted since the last take
    UsageDays takePending();

    // like the pending time, with the tentative time as active
    UsageDays snapshot(const SNow& now) const;

    bool      away() const;

  private:
    void                          charge(UsageDays& into, SteadyTime from, SteadyTime to, bool idle, const SNow& now) const;

    const std::chrono::time_zone* m_zone = nullptr;
    std::chrono::seconds          m_timeout{0};

    bool                          m_away = false;

    // everything before this is counted
    SteadyTime m_counted;

    UsageDays  m_pending;
};
