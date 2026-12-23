#pragma once

#include <cstdint>
#include <vector>

// of a chart's y axis, in seconds
struct SScale {
    uint32_t top  = 0;
    uint32_t step = 0;

    // from 0 to top, every step
    std::vector<uint32_t> ticks() const;

    bool                  operator==(const SScale&) const = default;
};

namespace Scale {
    // a round step, with the top over most and only a few ticks
    SScale fit(uint32_t most);
}
