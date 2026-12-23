#pragma once

#include "../common/Memory.hpp"
#include "../common/Reminders.hpp"

#include <filesystem>

namespace Hyprutils::State {
    class CKVStateFile;
}

/*
    Keeps what the user picked, only the daemon writes it.
*/
class CSettings {
  public:
    CSettings(const std::filesystem::path& path);
    ~CSettings();

    bool good() const;

    // the defaults for what's missing or wrong
    SReminderSettings reminder(eReminderKind kind) const;
    // false if it's not valid, or couldn't be saved
    bool setReminder(eReminderKind kind, const SReminderSettings& settings);

    // of the reminder sound, in percent
    uint32_t volume() const;
    // false if it's over the max, or couldn't be saved
    bool setVolume(uint32_t volume);

  private:
    UP<Hyprutils::State::CKVStateFile> m_file;
};
