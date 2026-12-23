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

  private:
    UP<Hyprutils::State::CKVStateFile> m_file;
};
