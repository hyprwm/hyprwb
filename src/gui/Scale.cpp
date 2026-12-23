#include "Scale.hpp"

#include <algorithm>
#include <array>

constexpr uint32_t MINUTE = 60;
constexpr uint32_t HOUR   = 60 * MINUTE;

// the steps it can take, smallest first
constexpr std::array<uint32_t, 9> STEPS = {15 * MINUTE, 30 * MINUTE, HOUR, 2 * HOUR, 3 * HOUR, 4 * HOUR, 6 * HOUR, 8 * HOUR, 12 * HOUR};
// over 0
constexpr uint32_t    MAX_TICKS = 4;

std::vector<uint32_t> SScale::ticks() const {
    std::vector<uint32_t> out;

    for (uint32_t tick = 0; step > 0 && tick <= top; tick += step) {
        out.emplace_back(tick);
    }

    return out;
}

SScale Scale::fit(uint32_t most) {
    for (const auto STEP : STEPS) {
        // at least one step, even for nothing
        const auto COUNT = std::max(1U, (most + STEP - 1) / STEP);

        if (COUNT <= MAX_TICKS)
            return {.top = COUNT * STEP, .step = STEP};
    }

    // past 2 days, but a day can't be
    const auto STEP = STEPS.back();
    return {.top = ((most + STEP - 1) / STEP) * STEP, .step = STEP};
}
