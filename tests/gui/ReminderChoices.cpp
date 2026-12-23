#include <gui/ReminderChoices.hpp>

#include <gtest/gtest.h>

using namespace std::chrono_literals;

TEST(ReminderChoices, presetsAreValid) {
    for (const auto KIND : REMINDER_KINDS) {
        for (const auto INTERVAL : ReminderChoices::intervals(KIND)) {
            for (const auto DURATION : ReminderChoices::durations(KIND)) {
                EXPECT_TRUE((SReminderSettings{.enabled = true, .interval = INTERVAL, .duration = DURATION, .sound = false}.valid()));
            }
        }

        // the defaults can be picked
        const auto DEFAULTS = Reminders::defaults(KIND);
        EXPECT_EQ(ReminderChoices::choose(ReminderChoices::intervals(KIND), DEFAULTS.interval).values, ReminderChoices::intervals(KIND));
        EXPECT_EQ(ReminderChoices::choose(ReminderChoices::durations(KIND), DEFAULTS.duration).values, ReminderChoices::durations(KIND));
    }
}

TEST(ReminderChoices, choosesPresets) {
    const auto CHOICE = ReminderChoices::choose({10min, 20min, 30min}, 20min);

    EXPECT_EQ(CHOICE.values.size(), 3U);
    EXPECT_EQ(CHOICE.current, 1U);
}

TEST(ReminderChoices, keepsOtherValues) {
    const auto BETWEEN = ReminderChoices::choose({10min, 20min, 30min}, 25min);
    EXPECT_EQ(BETWEEN.values, (std::vector<std::chrono::seconds>{10min, 20min, 25min, 30min}));
    EXPECT_EQ(BETWEEN.current, 2U);

    const auto AFTER = ReminderChoices::choose({10min, 20min}, 2h);
    EXPECT_EQ(AFTER.current, 2U);
}

TEST(ReminderChoices, statuses) {
    auto state = SReminderState{.settings = {.enabled = true, .interval = 20min, .duration = 20s, .sound = false}, .nextIn = 10min};

    EXPECT_EQ(ReminderChoices::status(state, 0s), "Next reminder in 10 minutes");
    EXPECT_EQ(ReminderChoices::status(state, 30s), "Next reminder in 10 minutes");
    EXPECT_EQ(ReminderChoices::status(state, 61s), "Next reminder in 9 minutes");
    EXPECT_EQ(ReminderChoices::status(state, 9min + 30s), "Next reminder in less than a minute");
    EXPECT_EQ(ReminderChoices::status(state, 1h), "Next reminder in less than a minute");

    state.nextIn = std::nullopt;
    EXPECT_EQ(ReminderChoices::status(state, 0s), "Waiting until you're back from your break");

    state.settings.enabled = false;
    EXPECT_EQ(ReminderChoices::status(state, 0s), "Off");
}
