#include "Format.hpp"
#include "Stats.hpp"

#include "../common/Memory.hpp"

#include <format>

using namespace std::chrono;

std::string Format::duration(uint32_t seconds) {
    if (seconds > 0 && seconds < 60)
        return "<1m";

    const auto HOURS   = seconds / 3600;
    const auto MINUTES = (seconds % 3600) / 60;

    if (HOURS == 0)
        return std::format("{}m", MINUTES);

    if (MINUTES == 0)
        return std::format("{}h", HOURS);

    return std::format("{}h {}m", HOURS, MINUTES);
}

std::string Format::minuteOfDay(uint16_t minute) {
    return std::format("{:02}:{:02}", minute / 60, minute % 60);
}

// e.g. Dec 7
static std::string monthDay(const year_month_day& day) {
    return std::format("{:%b} {}", day.month(), sc<unsigned>(day.day()));
}

std::string Format::day(const year_month_day& day, const year_month_day& today) {
    if (day == today)
        return "Today";

    if (sys_days{day} + days{1} == sys_days{today})
        return "Yesterday";

    return std::format("{:%a}, {}", weekday{sys_days{day}}, monthDay(day));
}

std::string Format::week(const year_month_day& monday, const year_month_day& today) {
    const auto THIS_WEEK = sys_days{Stats::weekStart(today)};

    if (sys_days{monday} == THIS_WEEK)
        return "This week";

    if (sys_days{monday} + weeks{1} == THIS_WEEK)
        return "Last week";

    return std::format("{} – {}", monthDay(monday), monthDay(sys_days{monday} + days{6}));
}
