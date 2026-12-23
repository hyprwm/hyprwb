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
