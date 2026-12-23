#include <common/Reminders.hpp>

#include <gtest/gtest.h>

using namespace std::chrono_literals;

TEST(Reminders, defaultsAreValidAndOff) {
    for (const auto KIND : REMINDER_KINDS) {
        EXPECT_TRUE(Reminders::defaults(KIND).valid());
        EXPECT_FALSE(Reminders::defaults(KIND).enabled);
    }
}

TEST(Reminders, validRanges) {
    EXPECT_TRUE((SReminderSettings{.enabled = true, .interval = 5min, .duration = 10s, .sound = false}.valid()));
    EXPECT_TRUE((SReminderSettings{.enabled = true, .interval = 4h, .duration = 1h, .sound = false}.valid()));
    EXPECT_FALSE((SReminderSettings{.enabled = true, .interval = 4min, .duration = 10s, .sound = false}.valid()));
    EXPECT_FALSE((SReminderSettings{.enabled = true, .interval = 5h, .duration = 10s, .sound = false}.valid()));
    EXPECT_FALSE((SReminderSettings{.enabled = true, .interval = 20min, .duration = 5s, .sound = false}.valid()));
    EXPECT_FALSE((SReminderSettings{.enabled = true, .interval = 20min, .duration = 20min, .sound = false}.valid()));
}

TEST(Reminders, describesTimes) {
    EXPECT_EQ(Reminders::describe(20s), "20 seconds");
    EXPECT_EQ(Reminders::describe(1s), "1 second");
    EXPECT_EQ(Reminders::describe(1min), "1 minute");
    EXPECT_EQ(Reminders::describe(45min), "45 minutes");
    EXPECT_EQ(Reminders::describe(1h), "1 hour");
    EXPECT_EQ(Reminders::describe(90min), "1 hour 30 minutes");
    EXPECT_EQ(Reminders::describe(2h + 1min), "2 hours 1 minute");
}

TEST(Reminders, quietVolumesAreQuiet) {
    EXPECT_FLOAT_EQ(Reminders::amplitude(0), 0.F);
    EXPECT_FLOAT_EQ(Reminders::amplitude(50), 0.125F);
    EXPECT_FLOAT_EQ(Reminders::amplitude(100), 1.F);
    EXPECT_FLOAT_EQ(Reminders::amplitude(250), 1.F);
}
