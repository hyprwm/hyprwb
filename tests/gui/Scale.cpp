#include <gui/Scale.hpp>

#include <gtest/gtest.h>

constexpr uint32_t MINUTE = 60;
constexpr uint32_t HOUR   = 60 * MINUTE;

TEST(Scale, fitsRoundSteps) {
    EXPECT_EQ(Scale::fit(0), (SScale{.top = 15 * MINUTE, .step = 15 * MINUTE}));
    EXPECT_EQ(Scale::fit(40 * MINUTE), (SScale{.top = 45 * MINUTE, .step = 15 * MINUTE}));
    EXPECT_EQ(Scale::fit(HOUR), (SScale{.top = HOUR, .step = 15 * MINUTE}));
    EXPECT_EQ(Scale::fit(HOUR + 1), (SScale{.top = 90 * MINUTE, .step = 30 * MINUTE}));
    EXPECT_EQ(Scale::fit(3 * HOUR + 10 * MINUTE), (SScale{.top = 4 * HOUR, .step = HOUR}));
    EXPECT_EQ(Scale::fit(9 * HOUR + 31 * MINUTE), (SScale{.top = 12 * HOUR, .step = 3 * HOUR}));
    EXPECT_EQ(Scale::fit(20 * HOUR), (SScale{.top = 24 * HOUR, .step = 6 * HOUR}));
}

TEST(Scale, ticks) {
    EXPECT_EQ((SScale{.top = 3 * HOUR, .step = HOUR}.ticks()), (std::vector<uint32_t>{0, HOUR, 2 * HOUR, 3 * HOUR}));
    EXPECT_TRUE(SScale{}.ticks().empty());
}
