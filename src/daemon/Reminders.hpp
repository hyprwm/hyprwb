#pragma once

#include "../common/Memory.hpp"
#include "../common/Reminders.hpp"

#include <hyprutils/signal/Signal.hpp>

#include <array>
#include <chrono>
#include <optional>

namespace Hyprtoolkit {
    class IBackend;
    class IIdleNotification;
    class CRepeatingTimer;
}

class CReminder;
class CSettings;

/*
    The break and the eyes reminders, with what they need to know when to remind.
*/
class CReminders {
  public:
    CReminders(const SP<Hyprtoolkit::IBackend>& backend, UP<CSettings>&& settings);
    ~CReminders();

    const SReminderSettings& settings(eReminderKind kind) const;
    // false if it's not valid, or couldn't be saved
    bool setSettings(eReminderKind kind, const SReminderSettings& settings);

    // of the sound, in percent
    uint32_t volume() const;
    // false if it's over the max, or couldn't be saved
    bool                                setVolume(uint32_t volume);

    std::optional<std::chrono::seconds> nextIn(eReminderKind kind) const;
    void                                snooze(eReminderKind kind);

    // the user is away, or back
    void onAway();
    void onReturned();
    // the system was suspended this long
    void onSuspended(std::chrono::seconds time);

    struct {
        // it's time
        Hyprutils::Signal::CSignalT<eReminderKind> remind;
        // the settings, or when it'll remind, changed
        Hyprutils::Signal::CSignalT<eReminderKind> changed;
        Hyprutils::Signal::CSignalT<>              volumeChanged;
    } m_events;

  private:
    struct SKind {
        UP<CReminder> reminder;
        // fires when the user's been idle as long as a break
        SP<Hyprtoolkit::IIdleNotification> breaks;
    };

    void                             watchBreaks(eReminderKind kind);
    void                             check();

    WP<Hyprtoolkit::IBackend>        m_backend;
    UP<CSettings>                    m_settings;
    std::array<SKind, 2>             m_kinds;
    SP<Hyprtoolkit::CRepeatingTimer> m_timer;
};
