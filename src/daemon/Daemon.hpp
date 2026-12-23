#pragma once

#include "../common/Memory.hpp"

#include <hyprutils/os/FileDescriptor.hpp>

#include <chrono>

namespace Hyprtoolkit {
    class IBackend;
    class IIdleNotification;
    class CRepeatingTimer;
}

class CTracker;
class CStorage;

class CDaemon {
  public:
    CDaemon(std::chrono::seconds idleTimeout);
    ~CDaemon();

    // returns the exit code
    int run();

  private:
    void                               watchIdle();
    bool                               blockSignals();
    void                               watchSignals();
    void                               flush();
    void                               quit();

    SP<Hyprtoolkit::IBackend>          m_backend;
    SP<Hyprtoolkit::IIdleNotification> m_idle;
    SP<Hyprtoolkit::CRepeatingTimer>   m_markTimer, m_flushTimer;
    UP<CTracker>                       m_tracker;
    UP<CStorage>                       m_storage;

    Hyprutils::OS::CFileDescriptor     m_signalFd;

    std::chrono::seconds               m_idleTimeout{0};
};
