#pragma once

#include "../common/Reminders.hpp"

#include <chrono>
#include <string>
#include <vector>

namespace ReminderChoices {
    // what can be picked, and which one is
    struct SChoice {
        std::vector<std::chrono::seconds> values;
        size_t                            current = 0;
    };

    std::vector<std::chrono::seconds> intervals(eReminderKind kind);
    // every one is shorter than every interval, so any two can be picked
    std::vector<std::chrono::seconds> durations(eReminderKind kind);

    // the presets, with value in its place if it isn't one of them, so it's never changed behind the user's back
    SChoice choose(std::vector<std::chrono::seconds> presets, std::chrono::seconds value);

    // e.g. Next reminder in 23 minutes, elapsed since the state was received
    std::string status(const SReminderState& state, std::chrono::seconds elapsed);
}
