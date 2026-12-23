#pragma once

#include "../common/Memory.hpp"
#include "../common/Reminders.hpp"
#include "../common/Usage.hpp"

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace Hyprwire {
    class IClientSocket;
}

class CCHyprwbCoreImpl;
class CCHyprwbCoreManagerObject;
class CCHyprwbUsageObject;
class CCHyprwbRemindersObject;

/*
    Talks to hyprwbd over hyprwb_core.
*/
class CClient {
  public:
    using UsageFn    = std::function<void(UsageDays&&)>;
    using ReminderFn = std::function<void(eReminderKind, const SReminderState&)>;
    using WarningsFn = std::function<void(std::vector<std::string>&&)>;
    using VolumeFn   = std::function<void(uint32_t)>;

    CClient();
    ~CClient();

    // false if hyprwbd isn't there
    bool connect(const std::filesystem::path& path);
    bool connected() const;

    // to dispatch when it's readable
    int fd() const;
    // false once hyprwbd is gone
    bool dispatch();

    // done gets the days from from to to, inclusive, that have any usage
    void getUsage(const std::chrono::year_month_day& from, const std::chrono::year_month_day& to, UsageFn&& done);

    // keeps on telling about the reminders while connected
    void watchReminders(ReminderFn&& onReminder, WarningsFn&& onWarnings, VolumeFn&& onVolume);
    void setReminder(eReminderKind kind, const SReminderSettings& settings);
    void testReminder(eReminderKind kind);
    // of the sound, in percent
    void setVolume(uint32_t volume);

  private:
    struct SRequest {
        SP<CCHyprwbUsageObject> object;
        UsageDays               days;
        UsageFn                 done;
    };

    void                          disconnect();
    void                          forget();

    SP<Hyprwire::IClientSocket>   m_socket;
    SP<CCHyprwbCoreImpl>          m_impl;
    SP<CCHyprwbCoreManagerObject> m_manager;
    SP<CCHyprwbRemindersObject>   m_reminders;

    std::vector<SP<SRequest>>     m_requests;
};
