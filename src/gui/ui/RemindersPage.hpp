#pragma once

#include "../../common/Memory.hpp"
#include "../../common/Reminders.hpp"

#include <hyprutils/signal/Signal.hpp>

#include <array>
#include <chrono>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    class IBackend;
    class IElement;
    class CCheckboxElement;
    class CColumnLayoutElement;
    class CComboboxElement;
    class CSliderElement;
    class CTextElement;
}

// turning the reminders on and off, and how often they remind
class CRemindersPage {
  public:
    CRemindersPage(SP<Hyprtoolkit::IBackend> backend);
    ~CRemindersPage();

    CRemindersPage(const CRemindersPage&) = delete;
    CRemindersPage(CRemindersPage&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    void                      setReminder(eReminderKind kind, const SReminderState& state);
    void                      setWarnings(std::vector<std::string>&& warnings);
    // of the sound, in percent
    void setVolume(uint32_t volume);
    // counts down to the next reminders
    void tick();

    struct {
        // the user changed it
        Hyprutils::Signal::CSignalT<eReminderKind, SReminderSettings> changed;
        // the user wants to see what it looks like
        Hyprutils::Signal::CSignalT<eReminderKind> test;
        // the user let go of the volume slider
        Hyprutils::Signal::CSignalT<uint32_t> volume;
    } m_events;

  private:
    struct SSection {
        SP<Hyprtoolkit::CCheckboxElement> enabled;
        SP<Hyprtoolkit::CCheckboxElement> sound;
        SP<Hyprtoolkit::CComboboxElement> interval;
        SP<Hyprtoolkit::CComboboxElement> duration;
        SP<Hyprtoolkit::CTextElement>     status;
        // what's hidden while it's off
        SP<Hyprtoolkit::CColumnLayoutElement> details;

        // what's in the comboboxes
        std::vector<std::chrono::seconds>     intervals, durations;

        SReminderState                        state;
        std::chrono::steady_clock::time_point received;
    };

    SP<Hyprtoolkit::IElement>     makeSection(eReminderKind kind);
    SP<Hyprtoolkit::IElement>     makeSound();
    SP<Hyprtoolkit::IElement>     makeRow(std::string&& label, const SP<Hyprtoolkit::IElement>& control);
    SP<Hyprtoolkit::CTextElement> makeText(std::string&& text, float scale = 1.F);

    // what the user picked, to the daemon
    void                                  send(eReminderKind kind);
    void                                  updateStatus(eReminderKind kind);

    WP<Hyprtoolkit::IBackend>             m_backend;
    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    SP<Hyprtoolkit::CTextElement>         m_warnings;
    SP<Hyprtoolkit::CSliderElement>       m_volume;
    std::array<SSection, 2>               m_sections;
};
