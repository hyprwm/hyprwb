#include "Reminders.hpp"

using namespace std::chrono_literals;

constexpr auto MIN_INTERVAL = 5min;
constexpr auto MAX_INTERVAL = 4h;
constexpr auto MIN_DURATION = 10s;
constexpr auto MAX_DURATION = 1h;

bool           SReminderSettings::valid() const {
    if (interval < MIN_INTERVAL || interval > MAX_INTERVAL)
        return false;

    if (duration < MIN_DURATION || duration > MAX_DURATION)
        return false;

    // it'd never be done
    return duration < interval;
}

SReminderSettings Reminders::defaults(eReminderKind kind) {
    switch (kind) {
        case REMINDER_BREAK: return {.enabled = false, .interval = 45min, .duration = 5min, .sound = false};
        case REMINDER_EYES: return {.enabled = false, .interval = 20min, .duration = 20s, .sound = false};
    }

    return {};
}

std::chrono::seconds Reminders::snooze(eReminderKind kind) {
    switch (kind) {
        case REMINDER_BREAK: return 10min;
        case REMINDER_EYES: return 5min;
    }

    return 5min;
}

std::string_view Reminders::name(eReminderKind kind) {
    switch (kind) {
        case REMINDER_BREAK: return "break";
        case REMINDER_EYES: return "eyes";
    }

    return "";
}
