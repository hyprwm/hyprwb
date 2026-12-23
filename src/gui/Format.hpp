#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace Format {
    // e.g. 3h 12m, 45m, or <1m for a bit
    std::string duration(uint32_t seconds);

    // a minute of the day, e.g. 08:05
    std::string minuteOfDay(uint16_t minute);

    // Today, Yesterday, or e.g. Mon, Dec 21
    std::string day(const std::chrono::year_month_day& day, const std::chrono::year_month_day& today);

    // This week, Last week, or e.g. Dec 14 – Dec 20, for the week from its Monday
    std::string week(const std::chrono::year_month_day& monday, const std::chrono::year_month_day& today);
}
