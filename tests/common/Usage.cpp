#include <common/Usage.hpp>

#include <gtest/gtest.h>

using namespace std::chrono;

TEST(Usage, datesRoundtrip) {
    constexpr auto DATE = 2026y / March / 5d;

    EXPECT_EQ(formatDate(DATE), "2026-03-05");
    EXPECT_EQ(parseDate("2026-03-05"), DATE);
}

TEST(Usage, rejectsBadDates) {
    EXPECT_FALSE(parseDate("2026-02-30"));
    EXPECT_FALSE(parseDate("2026-3-05"));
    EXPECT_FALSE(parseDate("2026-03-05x"));
    EXPECT_FALSE(parseDate("2026/03/05"));
    EXPECT_FALSE(parseDate("2026-0a-05"));
    EXPECT_FALSE(parseDate(""));
}

TEST(Usage, mergesDays) {
    SDayUsage a, b;
    a.hours[3]  = {.active = 10, .idle = 5};
    a.first     = 200;
    a.last      = 300;
    b.hours[3]  = {.active = 1, .idle = 1};
    b.hours[20] = {.active = 7, .idle = 0};
    b.first     = 250;
    b.last      = 1200;

    a.merge(b);

    EXPECT_EQ(a.hours[3], (SHourUsage{.active = 11, .idle = 6}));
    EXPECT_EQ(a.active(), 18U);
    EXPECT_EQ(a.idle(), 6U);
    EXPECT_EQ(a.screenTime(), 24U);
    EXPECT_EQ(a.first, 200);
    EXPECT_EQ(a.last, 1200);
}

TEST(Usage, mergeKeepsKnownTimes) {
    SDayUsage a, b;
    b.first = 30;

    a.merge(b);

    EXPECT_EQ(a.first, 30);
    EXPECT_FALSE(a.last);
}

TEST(Usage, mergesApps) {
    SDayUsage a, b;
    a.apps["kitty"] = {.active = 10, .idle = 2};
    b.apps["kitty"] = {.active = 5, .idle = 0};
    b.apps[""]      = {.active = 1, .idle = 1};

    a.merge(b);

    EXPECT_EQ(a.apps.size(), 2U);
    EXPECT_EQ(a.apps["kitty"], (SAppUsage{.active = 15, .idle = 2}));
    EXPECT_EQ(a.apps[""], (SAppUsage{.active = 1, .idle = 1}));
}
