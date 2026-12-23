#pragma once

#include "../common/Usage.hpp"

#include <chrono>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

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

    Once it's told which app is focused, the time goes to the app too, to whichever was focused then.
*/
class CTracker {
  public:
    CTracker(const std::chrono::time_zone* zone, std::chrono::seconds idleTimeout, const SNow& now);

    // count everything that's not tentative anymore
    void mark(const SNow& now);

    void onIdled(const SNow& now);
    void onResumed(const SNow& now);
    // "" for none, or no app id
    void onAppChanged(const SNow& now, std::string appId);

    // count the tentative time as active too, e.g. when quitting
    void markAll(const SNow& now);

    // the time counted since the last take
    UsageDays takePending();

    // like the pending time, with the tentative time as active
    UsageDays snapshot(const SNow& now) const;

    bool      away() const;

  private:
    struct SFocus {
        SteadyTime  since;
        std::string appId;
    };

    // split by the focused apps
    void charge(UsageDays& into, SteadyTime from, SteadyTime to, bool idle, const SNow& now) const;
    void chargeSpan(UsageDays& into, SteadyTime from, SteadyTime to, bool idle, std::optional<std::string_view> appId, const SNow& now) const;
    // and forget what's not needed for the rest
    void                          countedUntil(SteadyTime time);

    const std::chrono::time_zone* m_zone = nullptr;
    std::chrono::seconds          m_timeout{0};

    bool                          m_away = false;

    // everything before this is counted
    SteadyTime m_counted;

    UsageDays  m_pending;

    // from before m_counted on, empty if the apps aren't known
    std::vector<SFocus>        m_focus;
    std::optional<std::string> m_app;
};
