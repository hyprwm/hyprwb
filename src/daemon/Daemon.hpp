#pragma once

#include "../common/Memory.hpp"
#include "../common/Usage.hpp"
#include "../common/Reminders.hpp"
#include "Time.hpp"

#include <hyprutils/os/FileDescriptor.hpp>

#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    class IBackend;
    class IIdleNotification;
    class CRepeatingTimer;
}

class CTracker;
class CStorage;
class CServer;
class CFocus;
class CReminders;
class CNotifier;
class CSound;

class CDaemon {
  public:
    struct SOptions {
        // without input, until the user's away
        std::chrono::seconds idleTimeout{0};
        // where the usage and the settings are kept
        std::filesystem::path store, settings;
    };

    CDaemon(SOptions&& options);
    ~CDaemon();

    // returns the exit code
    int run();

  private:
    void                               watchIdle();
    void                               watchFocus();
    void                               remind();
    void                               showReminder(eReminderKind kind);
    std::vector<std::string>           warnings() const;
    void                               mark();
    void                               serve();
    UsageDays                          usage(const std::chrono::year_month_day& from, const std::chrono::year_month_day& to) const;
    bool                               blockSignals();
    void                               watchSignals();
    void                               flush();
    void                               quit();

    SP<Hyprtoolkit::IBackend>          m_backend;
    SP<Hyprtoolkit::IIdleNotification> m_idle;
    SP<Hyprtoolkit::CRepeatingTimer>   m_markTimer, m_flushTimer;
    UP<CTracker>                       m_tracker;
    UP<CStorage>                       m_storage;
    UP<CServer>                        m_server;
    UP<CFocus>                         m_focus;
    UP<CReminders>                     m_reminders;
    UP<CNotifier>                      m_notifier;
    UP<CSound>                         m_sound;

    Hyprutils::OS::CFileDescriptor     m_signalFd;

    SOptions                           m_options;

    // to tell suspends
    SNow m_lastMark;
};
