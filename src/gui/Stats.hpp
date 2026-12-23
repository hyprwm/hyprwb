#pragma once

#include "../common/Usage.hpp"

#include <chrono>
#include <optional>

namespace Stats {
    // the Monday of its week
    std::chrono::year_month_day weekStart(const std::chrono::year_month_day& day);

    // the days from from to to, inclusive, as one
    SDayUsage total(const UsageDays& days, const std::chrono::year_month_day& from, const std::chrono::year_month_day& to);

    // of the screen time, over the days from from to to that have any
    std::optional<uint32_t> dailyAverage(const UsageDays& days, const std::chrono::year_month_day& from, const std::chrono::year_month_day& to);

    // how much more or less now is than before, in percent. Unknown if there was nothing before
    std::optional<int> change(uint32_t before, uint32_t now);
}
