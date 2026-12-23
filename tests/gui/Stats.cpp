#include <gui/Format.hpp>
#include <gui/Stats.hpp>

#include <gtest/gtest.h>

using namespace std::chrono;

constexpr auto   MONDAY    = 2026y / December / 21d;
constexpr auto   WEDNESDAY = 2026y / December / 23d;
constexpr auto   SUNDAY    = 2026y / December / 27d;

static SDayUsage usage(uint32_t active, uint32_t idle) {
    SDayUsage u;
    u.hours[12] = {.active = active, .idle = idle};
    return u;
}

TEST(Stats, weekStartsOnMonday) {
    EXPECT_EQ(Stats::weekStart(MONDAY), MONDAY);
    EXPECT_EQ(Stats::weekStart(WEDNESDAY), MONDAY);
    EXPECT_EQ(Stats::weekStart(SUNDAY), MONDAY);
    EXPECT_EQ(Stats::weekStart(2027y / January / 1d), 2026y / December / 28d);
}

TEST(Stats, totalsTheRange) {
    const auto DAYS = UsageDays{
        {2026y / December / 20d, usage(1000, 0)},
        {MONDAY, usage(100, 10)},
        {SUNDAY, usage(200, 20)},
        {2026y / December / 28d, usage(1000, 0)},
    };

    const auto TOTAL = Stats::total(DAYS, MONDAY, SUNDAY);
    EXPECT_EQ(TOTAL.active(), 300U);
    EXPECT_EQ(TOTAL.idle(), 30U);
}

TEST(Stats, averagesUsedDays) {
    const auto DAYS = UsageDays{
        {MONDAY, usage(100, 0)},
        {WEDNESDAY, usage(250, 50)},
        {SUNDAY, {}},
    };

    EXPECT_EQ(Stats::dailyAverage(DAYS, MONDAY, SUNDAY), 200U);
    EXPECT_FALSE(Stats::dailyAverage(DAYS, SUNDAY, SUNDAY));
}

TEST(Stats, changes) {
    EXPECT_EQ(Stats::change(100, 150), 50);
    EXPECT_EQ(Stats::change(300, 200), -33);
    EXPECT_EQ(Stats::change(100, 100), 0);
    EXPECT_FALSE(Stats::change(0, 100));
}

TEST(Format, durations) {
    EXPECT_EQ(Format::duration(0), "0m");
    EXPECT_EQ(Format::duration(30), "<1m");
    EXPECT_EQ(Format::duration(45 * 60 + 59), "45m");
    EXPECT_EQ(Format::duration(2 * 3600), "2h");
    EXPECT_EQ(Format::duration(3 * 3600 + 12 * 60), "3h 12m");
}

TEST(Format, minutesOfDay) {
    EXPECT_EQ(Format::minuteOfDay(0), "00:00");
    EXPECT_EQ(Format::minuteOfDay(8 * 60 + 5), "08:05");
    EXPECT_EQ(Format::minuteOfDay(1439), "23:59");
}

TEST(Format, days) {
    EXPECT_EQ(Format::day(WEDNESDAY, WEDNESDAY), "Today");
    EXPECT_EQ(Format::day(2026y / December / 22d, WEDNESDAY), "Yesterday");
    EXPECT_EQ(Format::day(MONDAY, WEDNESDAY), "Mon, Dec 21");
}

TEST(Format, weeks) {
    EXPECT_EQ(Format::week(MONDAY, WEDNESDAY), "This week");
    EXPECT_EQ(Format::week(2026y / December / 14d, WEDNESDAY), "Last week");
    EXPECT_EQ(Format::week(2026y / December / 7d, WEDNESDAY), "Dec 7 – Dec 13");
}
