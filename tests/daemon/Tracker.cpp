#include <daemon/Tracker.hpp>

#include <gtest/gtest.h>

using namespace std::chrono;
using namespace std::chrono_literals;

constexpr auto  DAY     = 2026y / December / 23d;
constexpr auto  NEXT    = 2026y / December / 24d;
constexpr auto  TIMEOUT = 5min;

static WallTime at(year_month_day day, hours h, minutes m) {
    return sys_days{day} + h + m;
}

// a clock where the steady time started with the wall time, unless suspended
class CFakeClock {
  public:
    CFakeClock(WallTime start) : m_now{.steady = SteadyTime{seconds{1000}}, .wall = start} {
        ;
    }

    const SNow& now() const {
        return m_now;
    }

    const SNow& pass(seconds s) {
        m_now.steady += s;
        m_now.wall += s;
        return m_now;
    }

    const SNow& suspend(seconds s) {
        m_now.wall += s;
        return m_now;
    }

  private:
    SNow m_now;
};

static const time_zone* utc() {
    return locate_zone("UTC");
}

TEST(Tracker, onlyCountsWhatIsntTentative) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.mark(clock.pass(2min));
    EXPECT_TRUE(tracker.takePending().empty());

    tracker.mark(clock.pass(8min));
    const auto PENDING = tracker.takePending();

    ASSERT_TRUE(PENDING.contains(DAY));
    EXPECT_EQ(PENDING.at(DAY).hours[10].active, 300U);
    EXPECT_EQ(PENDING.at(DAY).idle(), 0U);
    EXPECT_EQ(PENDING.at(DAY).first, 600);
    EXPECT_EQ(PENDING.at(DAY).last, 604);
}

TEST(Tracker, snapshotCountsTentativeAsActive) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.mark(clock.pass(10min));
    const auto SNAPSHOT = tracker.snapshot(clock.now());

    EXPECT_EQ(SNAPSHOT.at(DAY).active(), 600U);
    EXPECT_EQ(SNAPSHOT.at(DAY).last, 609);

    // a snapshot doesn't count anything
    EXPECT_EQ(tracker.takePending().at(DAY).active(), 300U);
}

TEST(Tracker, idleIsTheTimeoutBeforeAway) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.mark(clock.pass(7min));
    tracker.onIdled(clock.pass(3min));
    EXPECT_TRUE(tracker.away());

    // nothing is counted while away
    const auto BEFORE = tracker.snapshot(clock.now());
    tracker.mark(clock.pass(1h));
    EXPECT_EQ(BEFORE, tracker.snapshot(clock.now()));

    const auto PENDING = tracker.takePending();
    EXPECT_EQ(PENDING.at(DAY).active(), 300U);
    EXPECT_EQ(PENDING.at(DAY).idle(), 300U);
    EXPECT_EQ(PENDING.at(DAY).last, 604);
}

TEST(Tracker, resumingCountsAgain) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.onIdled(clock.pass(TIMEOUT));
    tracker.onResumed(clock.pass(55min));
    EXPECT_FALSE(tracker.away());

    tracker.markAll(clock.pass(10min));
    const auto PENDING = tracker.takePending();

    // idle right away, nothing was active before
    EXPECT_EQ(PENDING.at(DAY).hours[10].active, 0U);
    EXPECT_EQ(PENDING.at(DAY).hours[10].idle, 300U);
    EXPECT_EQ(PENDING.at(DAY).hours[11].active, 600U);
    EXPECT_EQ(PENDING.at(DAY).first, 660);
}

TEST(Tracker, splitsHoursAndDays) {
    CFakeClock clock{at(DAY, 23h, 58min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.markAll(clock.pass(5min));
    const auto PENDING = tracker.takePending();

    ASSERT_EQ(PENDING.size(), 2U);
    EXPECT_EQ(PENDING.at(DAY).hours[23].active, 120U);
    EXPECT_EQ(PENDING.at(DAY).first, 1438);
    EXPECT_EQ(PENDING.at(DAY).last, 1439);
    EXPECT_EQ(PENDING.at(NEXT).hours[0].active, 180U);
    EXPECT_EQ(PENDING.at(NEXT).first, 0);
    EXPECT_EQ(PENDING.at(NEXT).last, 2);
}

TEST(Tracker, splitsLocalHours) {
    // UTC+05:30, so 10:20 UTC is 15:50
    CFakeClock clock{at(DAY, 10h, 20min)};
    CTracker   tracker{locate_zone("Asia/Kolkata"), TIMEOUT, clock.now()};

    tracker.markAll(clock.pass(20min));
    const auto PENDING = tracker.takePending();

    EXPECT_EQ(PENDING.at(DAY).hours[15].active, 600U);
    EXPECT_EQ(PENDING.at(DAY).hours[16].active, 600U);
}

TEST(Tracker, skipsSuspend) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    clock.pass(1min);
    clock.suspend(2h);
    tracker.markAll(clock.pass(1min));

    const auto PENDING = tracker.takePending();
    EXPECT_EQ(PENDING.at(DAY).active(), 120U);
    EXPECT_EQ(PENDING.at(DAY).hours[12].active, 120U);
}

TEST(Tracker, takingClearsPending) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.markAll(clock.pass(10min));
    EXPECT_FALSE(tracker.takePending().empty());

    tracker.markAll(clock.pass(1min));
    EXPECT_EQ(tracker.takePending().at(DAY).active(), 60U);
}

TEST(Tracker, noAppsUntilToldAbout) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.markAll(clock.pass(10min));
    EXPECT_TRUE(tracker.takePending().at(DAY).apps.empty());
}

TEST(Tracker, splitsApps) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    // what was before it was known goes to the first one
    tracker.onAppChanged(clock.pass(1min), "kitty");
    tracker.onAppChanged(clock.pass(4min), "firefox");
    tracker.onAppChanged(clock.pass(2min), "firefox");
    tracker.onAppChanged(clock.pass(1min), "");
    tracker.markAll(clock.pass(2min));

    const auto APPS = tracker.takePending().at(DAY).apps;
    ASSERT_EQ(APPS.size(), 3U);
    EXPECT_EQ(APPS.at("kitty").active, 300U);
    EXPECT_EQ(APPS.at("firefox").active, 180U);
    EXPECT_EQ(APPS.at("").active, 120U);
}

TEST(Tracker, appsSurviveCounting) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.onAppChanged(clock.now(), "kitty");
    tracker.onAppChanged(clock.pass(3min), "firefox");

    // only kitty's 3 minutes are sure
    tracker.mark(clock.pass(5min));
    auto pending = tracker.takePending();
    EXPECT_EQ(pending.at(DAY).apps.at("kitty").active, 180U);
    EXPECT_FALSE(pending.at(DAY).apps.contains("firefox"));

    tracker.markAll(clock.pass(2min));
    pending = tracker.takePending();
    EXPECT_EQ(pending.at(DAY).apps.at("firefox").active, 420U);
    EXPECT_FALSE(pending.at(DAY).apps.contains("kitty"));
}

TEST(Tracker, idleGoesToTheAppFocusedThen) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.onAppChanged(clock.now(), "kitty");
    // e.g. it popped up, the last input was at 2 minutes
    tracker.onAppChanged(clock.pass(3min), "mpv");
    tracker.onIdled(clock.pass(4min));

    const auto APPS = tracker.takePending().at(DAY).apps;
    EXPECT_EQ(APPS.at("kitty"), (SAppUsage{.active = 120, .idle = 60}));
    EXPECT_EQ(APPS.at("mpv"), (SAppUsage{.active = 0, .idle = 240}));
}

TEST(Tracker, resumesWithTheFocusedApp) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.onAppChanged(clock.now(), "kitty");
    tracker.onIdled(clock.pass(TIMEOUT));
    tracker.takePending();

    tracker.onAppChanged(clock.pass(10min), "firefox");
    tracker.onAppChanged(clock.pass(10min), "mpv");
    tracker.onResumed(clock.pass(1min));
    tracker.markAll(clock.pass(2min));

    const auto APPS = tracker.takePending().at(DAY).apps;
    ASSERT_EQ(APPS.size(), 1U);
    EXPECT_EQ(APPS.at("mpv").active, 120U);
}

TEST(Tracker, splitsAppsAcrossHours) {
    CFakeClock clock{at(DAY, 10h, 58min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.onAppChanged(clock.now(), "kitty");
    tracker.markAll(clock.pass(4min));

    const auto PENDING = tracker.takePending().at(DAY);
    EXPECT_EQ(PENDING.apps.at("kitty").active, 240U);
    EXPECT_EQ(PENDING.hours[10].active, 120U);
    EXPECT_EQ(PENDING.hours[11].active, 120U);
}

TEST(Tracker, snapshotSplitsTentativeApps) {
    CFakeClock clock{at(DAY, 10h, 0min)};
    CTracker   tracker{utc(), TIMEOUT, clock.now()};

    tracker.onAppChanged(clock.now(), "kitty");
    tracker.onAppChanged(clock.pass(1min), "firefox");

    const auto APPS = tracker.snapshot(clock.pass(1min)).at(DAY).apps;
    EXPECT_EQ(APPS.at("kitty").active, 60U);
    EXPECT_EQ(APPS.at("firefox").active, 60U);
}
