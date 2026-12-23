#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// in the order of the protocol's reminder_kind
enum eReminderKind : uint8_t {
    REMINDER_BREAK = 0,
    REMINDER_EYES,
};

constexpr std::array<eReminderKind, 2> REMINDER_KINDS = {REMINDER_BREAK, REMINDER_EYES};

struct SReminderSettings {
    bool enabled = false;
    // of use until it reminds
    std::chrono::seconds interval{0};
    // of the break, being idle this long is one
    std::chrono::seconds duration{0};
    bool                 sound = false;

    // in the ranges the protocol takes
    bool valid() const;

    bool operator==(const SReminderSettings&) const = default;
};

// what a reminder is doing
struct SReminderState {
    SReminderSettings settings;
    // until it reminds, nothing if it's off or not counting right now
    std::optional<std::chrono::seconds> nextIn;
};

namespace Reminders {
    // of the sound, in percent
    constexpr uint32_t DEFAULT_VOLUME = 50;
    constexpr uint32_t MAX_VOLUME     = 100;

    // what to scale the sound by, from 0 to 1, for a volume that sounds as loud as it says
    float             amplitude(uint32_t volume);

    SReminderSettings defaults(eReminderKind kind);

    // how much later a snoozed one reminds again
    std::chrono::seconds snooze(eReminderKind kind);

    // e.g. 20 seconds, 5 minutes, 1 hour 30 minutes
    std::string describe(std::chrono::seconds time);

    // e.g. for keys, "break" or "eyes"
    std::string_view name(eReminderKind kind);
}
