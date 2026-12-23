#pragma once

#include "../common/Memory.hpp"
#include "../common/Reminders.hpp"

#include <hyprutils/os/FileDescriptor.hpp>

#include <array>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    class IBackend;
}

/*
    Shows reminders with notify-send, with a snooze button where the notification daemon has them.
*/
class CNotifier {
  public:
    CNotifier(const SP<Hyprtoolkit::IBackend>& backend);
    ~CNotifier();

    // false if there's no notify-send
    bool available() const;

    // replaces the last one of its kind. onSnooze is called if the user snoozes it
    void notify(eReminderKind kind, const SReminderSettings& settings, std::function<void()>&& onSnooze);

    // what notify-send printed, the id and then the picked action
    struct SOutput {
        std::optional<uint32_t> id;
        bool                    snoozed = false;
    };

    static SOutput parseOutput(std::string_view output);

  private:
    // a notify-send waiting for the user
    struct SShown {
        Hyprutils::OS::CFileDescriptor out;
        std::string                    output;
        eReminderKind                  kind = REMINDER_BREAK;
        std::function<void()>          onSnooze;
    };

    void                                   onReadable(const SP<SShown>& shown);

    WP<Hyprtoolkit::IBackend>              m_backend;
    std::optional<std::filesystem::path>   m_notifySend;

    std::array<std::optional<uint32_t>, 2> m_lastIds;
    std::vector<SP<SShown>>                m_shown;
};
