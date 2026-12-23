#include "Stats.hpp"

#include "../common/Memory.hpp"

#include <cmath>

using namespace std::chrono;

year_month_day Stats::weekStart(const year_month_day& day) {
    const auto DAYS = sys_days{day};
    return DAYS - (weekday{DAYS} - Monday);
}

SDayUsage Stats::total(const UsageDays& days, const year_month_day& from, const year_month_day& to) {
    SDayUsage total;

    for (auto it = days.lower_bound(from); it != days.end() && it->first <= to; ++it) {
        total.merge(it->second);
    }

    return total;
}

std::optional<uint32_t> Stats::dailyAverage(const UsageDays& days, const year_month_day& from, const year_month_day& to) {
    uint64_t sum  = 0;
    uint32_t used = 0;

    for (auto it = days.lower_bound(from); it != days.end() && it->first <= to; ++it) {
        const auto SCREEN_TIME = it->second.screenTime();
        if (SCREEN_TIME == 0)
            continue;

        sum += SCREEN_TIME;
        ++used;
    }

    if (used == 0)
        return std::nullopt;

    return sc<uint32_t>(sum / used);
}

std::optional<int> Stats::change(uint32_t before, uint32_t now) {
    if (before == 0)
        return std::nullopt;

    return sc<int>(std::lround((sc<double>(now) - sc<double>(before)) * 100.0 / sc<double>(before)));
}
