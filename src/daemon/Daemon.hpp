#pragma once

#include "../common/Memory.hpp"
#include "../common/Usage.hpp"

#include <hyprutils/os/FileDescriptor.hpp>

#include <chrono>
#include <filesystem>

namespace Hyprtoolkit {
    class IBackend;
    class IIdleNotification;
    class CRepeatingTimer;
}

class CTracker;
class CStorage;
class CServer;
class CFocus;

class CDaemon {
  public:
    // the usage is kept in store
    CDaemon(std::chrono::seconds idleTimeout, std::filesystem::path store);
    ~CDaemon();

    // returns the exit code
    int run();

  private:
    void                               watchIdle();
    void                               watchFocus();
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

    Hyprutils::OS::CFileDescriptor     m_signalFd;

    std::chrono::seconds               m_idleTimeout{0};
    std::filesystem::path              m_store;
};
