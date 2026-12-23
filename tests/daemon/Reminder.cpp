#include <daemon/Reminder.hpp>

#include <gtest/gtest.h>

using namespace std::chrono;
using namespace std::chrono_literals;

constexpr auto START = SteadyTime{seconds{1000}};
constexpr auto ON    = SReminderSettings{.enabled = true, .interval = 20min, .duration = 1min, .sound = false};

TEST(Reminder, remindsAfterTheInterval) {
    CReminder reminder{ON, START};

    EXPECT_FALSE(reminder.due(START + 19min));
    EXPECT_EQ(reminder.nextIn(START + 19min), 1min);
    EXPECT_TRUE(reminder.due(START + 20min));
}

TEST(Reminder, offNeverReminds) {
    CReminder reminder{SReminderSettings{.enabled = false, .interval = 20min, .duration = 1min, .sound = false}, START};

    EXPECT_FALSE(reminder.due(START + 2h));
    EXPECT_FALSE(reminder.nextIn(START));
}

TEST(Reminder, remindsAgainUntilABreak) {
    CReminder reminder{ON, START};

    reminder.reminded(START + 20min);
    EXPECT_FALSE(reminder.due(START + 39min));
    EXPECT_TRUE(reminder.due(START + 40min));
}

TEST(Reminder, aBreakStartsOver) {
    CReminder reminder{ON, START};

    reminder.onBreakStarted(START + 15min);
    EXPECT_FALSE(reminder.due(START + 2h));
    EXPECT_FALSE(reminder.nextIn(START + 2h));

    reminder.onBreakEnded(START + 2h);
    EXPECT_EQ(reminder.nextIn(START + 2h), 20min);
}

TEST(Reminder, beingAwayPauses) {
    CReminder reminder{ON, START};

    reminder.onAway(START + 10min);
    EXPECT_FALSE(reminder.due(START + 1h));

    // not long enough for a break, it goes on from where it was
    reminder.onReturned(START + 1h);
    EXPECT_EQ(reminder.nextIn(START + 1h), 10min);
    EXPECT_TRUE(reminder.due(START + 1h + 10min));
}

TEST(Reminder, awayAndOnABreakResumesOnceBothAreOver) {
    CReminder reminder{ON, START};

    reminder.onAway(START + 5min);
    reminder.onBreakStarted(START + 6min);
    reminder.onReturned(START + 10min);
    EXPECT_FALSE(reminder.nextIn(START + 10min));

    reminder.onBreakEnded(START + 10min);
    EXPECT_EQ(reminder.nextIn(START + 10min), 20min);
}

TEST(Reminder, aLongSuspendIsABreak) {
    CReminder reminder{ON, START};

    reminder.onSuspended(30s, START + 10min);
    EXPECT_EQ(reminder.nextIn(START + 10min), 10min);

    reminder.onSuspended(1min, START + 10min);
    EXPECT_EQ(reminder.nextIn(START + 10min), 20min);
}

TEST(Reminder, snoozes) {
    CReminder reminder{ON, START};

    reminder.snooze(5min, START + 20min);
    EXPECT_FALSE(reminder.due(START + 24min));
    EXPECT_TRUE(reminder.due(START + 25min));
}

TEST(Reminder, newSettingsStartOver) {
    CReminder reminder{ON, START};

    reminder.setSettings(SReminderSettings{.enabled = true, .interval = 30min, .duration = 1min, .sound = true}, START + 15min);
    EXPECT_EQ(reminder.nextIn(START + 15min), 30min);
}

TEST(Time, suspends) {
    const auto BEFORE = SNow{.steady = START, .wall = sys_days{2026y / December / 23d} + 10h};
    auto       after  = SNow{.steady = START + 1min, .wall = BEFORE.wall + 1min};

    EXPECT_EQ(after.suspendedSince(BEFORE), 0s);

    after.wall += 2h;
    EXPECT_EQ(after.suspendedSince(BEFORE), 2h);

    // set back by hand
    after.wall -= 5h;
    EXPECT_EQ(after.suspendedSince(BEFORE), 0s);
}
