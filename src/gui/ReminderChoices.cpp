#include "ReminderChoices.hpp"

#include "../common/Memory.hpp"

#include <algorithm>
#include <format>

using namespace std::chrono;
using namespace std::chrono_literals;

std::vector<seconds> ReminderChoices::intervals(eReminderKind kind) {
    switch (kind) {
        case REMINDER_BREAK: return {15min, 30min, 45min, 1h, 90min, 2h};
        case REMINDER_EYES: return {10min, 15min, 20min, 30min, 45min, 1h};
    }

    return {};
}

std::vector<seconds> ReminderChoices::durations(eReminderKind kind) {
    switch (kind) {
        case REMINDER_BREAK: return {1min, 3min, 5min, 10min};
        case REMINDER_EYES: return {20s, 30s, 1min, 2min};
    }

    return {};
}

ReminderChoices::SChoice ReminderChoices::choose(std::vector<seconds> presets, seconds value) {
    const auto IT = std::ranges::lower_bound(presets, value);

    if (IT == presets.end() || *IT != value)
        presets.insert(IT, value);

    const auto CURRENT = sc<size_t>(std::ranges::find(presets, value) - presets.begin());
    return {.values = std::move(presets), .current = CURRENT};
}

std::string ReminderChoices::status(const SReminderState& state, seconds elapsed) {
    if (!state.settings.enabled)
        return "Off";

    if (!state.nextIn)
        return "Waiting until you're back from your break";

    const auto LEFT = std::max(0s, *state.nextIn - elapsed);
    if (LEFT < 1min)
        return "Next reminder in less than a minute";

    // in whole minutes, the seconds don't matter here
    return std::format("Next reminder in {}", Reminders::describe(ceil<minutes>(LEFT)));
}
