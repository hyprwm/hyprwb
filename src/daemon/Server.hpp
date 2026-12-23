#pragma once

#include "../common/Memory.hpp"
#include "../common/Reminders.hpp"
#include "../common/Usage.hpp"

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace Hyprwire {
    class IServerSocket;
}

class CHyprwbCoreImpl;
class CHyprwbCoreManagerObject;
class CHyprwbUsageObject;
class CHyprwbRemindersObject;

/*
    Serves hyprwb_core, for hyprwb to get the usage from, and change the reminders.
*/
class CServer {
  public:
    // what it serves
    struct SHandlers {
        // the days from from to to, inclusive, that have any usage
        std::function<UsageDays(const std::chrono::year_month_day& from, const std::chrono::year_month_day& to)> usage;

        std::function<SReminderState(eReminderKind kind)>                                                        reminder;
        // false if it couldn't be changed, it's always valid
        std::function<bool(eReminderKind kind, const SReminderSettings& settings)> setReminder;
        std::function<void(eReminderKind kind)>                                    testReminder;
        // in percent
        std::function<uint32_t()> volume;
        // false if it couldn't be changed, it's always valid
        std::function<bool(uint32_t volume)> setVolume;
        // what keeps the reminders from working
        std::function<std::vector<std::string>()> warnings;
    };

    CServer(const std::filesystem::path& path, SHandlers&& handlers);
    ~CServer();

    bool good() const;

    // tell everyone
    void reminderChanged(eReminderKind kind);
    void warningsChanged();
    void volumeChanged();

    // to dispatch when it's readable
    int  fd() const;
    void dispatch();

  private:
    void                                      bind(SP<CHyprwbCoreManagerObject> manager);
    void                                      sendUsage(const SP<CHyprwbCoreManagerObject>& manager, uint32_t seq, const char* from, const char* to);
    void                                      makeReminders(const SP<CHyprwbCoreManagerObject>& manager, uint32_t seq);
    void                                      sendReminder(const SP<CHyprwbRemindersObject>& object, eReminderKind kind);
    void                                      sendWarnings(const SP<CHyprwbRemindersObject>& object);

    SP<Hyprwire::IServerSocket>               m_socket;
    SP<CHyprwbCoreImpl>                       m_impl;

    std::vector<SP<CHyprwbCoreManagerObject>> m_managers;
    std::vector<SP<CHyprwbUsageObject>>       m_usages;
    std::vector<SP<CHyprwbRemindersObject>>   m_reminders;

    SHandlers                                 m_handlers;
    std::filesystem::path                     m_path;
};
