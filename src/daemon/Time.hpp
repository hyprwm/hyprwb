#pragma once

#include <chrono>

using SteadyTime = std::chrono::time_point<std::chrono::steady_clock, std::chrono::seconds>;
using WallTime   = std::chrono::sys_seconds;

struct SNow {
    // doesn't go on while suspended
    SteadyTime  steady;
    WallTime    wall;

    static SNow current();

    // how long it was suspended since before, about. The wall clock went on, but not the steady one
    std::chrono::seconds suspendedSince(const SNow& before) const;
};
