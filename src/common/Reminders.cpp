#include "Reminders.hpp"
#include "Memory.hpp"

#include <algorithm>
#include <format>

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

float Reminders::amplitude(uint32_t volume) {
    // loudness isn't linear, a cubic curve is close, like most volume sliders
    const auto LINEAR = std::min(volume, MAX_VOLUME) / sc<float>(MAX_VOLUME);
    return LINEAR * LINEAR * LINEAR;
}

std::chrono::seconds Reminders::snooze(eReminderKind kind) {
    switch (kind) {
        case REMINDER_BREAK: return 10min;
        case REMINDER_EYES: return 5min;
    }

    return 5min;
}

static std::string count(long long n, std::string_view what) {
    return std::format("{} {}{}", n, what, n == 1 ? "" : "s");
}

std::string Reminders::describe(std::chrono::seconds time) {
    const auto HOURS   = time.count() / 3600;
    const auto MINUTES = (time.count() % 3600) / 60;
    const auto SECONDS = time.count() % 60;

    if (HOURS == 0 && MINUTES == 0)
        return count(SECONDS, "second");

    if (HOURS == 0)
        return count(MINUTES, "minute");

    if (MINUTES == 0)
        return count(HOURS, "hour");

    return std::format("{} {}", count(HOURS, "hour"), count(MINUTES, "minute"));
}

std::string_view Reminders::name(eReminderKind kind) {
    switch (kind) {
        case REMINDER_BREAK: return "break";
        case REMINDER_EYES: return "eyes";
    }

    return "";
}
