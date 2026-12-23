#include <daemon/Notifier.hpp>

#include <gtest/gtest.h>

TEST(Notifier, parsesWhatNotifySendPrints) {
    EXPECT_FALSE(CNotifier::parseOutput("").id);
    // not a whole line yet
    EXPECT_FALSE(CNotifier::parseOutput("12").id);

    const auto SHOWN = CNotifier::parseOutput("12\n");
    EXPECT_EQ(SHOWN.id, 12U);
    EXPECT_FALSE(SHOWN.snoozed);

    const auto SNOOZED = CNotifier::parseOutput("12\nsnooze\n");
    EXPECT_EQ(SNOOZED.id, 12U);
    EXPECT_TRUE(SNOOZED.snoozed);

    EXPECT_FALSE(CNotifier::parseOutput("12\nsomething\n").snoozed);
}
