#pragma once

#include "../common/Memory.hpp"
#include "View.hpp"

#include <hyprutils/signal/Listener.hpp>

namespace Hyprtoolkit {
    class IBackend;
    class CRepeatingTimer;
}

class CClient;
class CWellbeing;

class CApp {
  public:
    CApp(eView view);
    ~CApp();

    // returns the exit code
    int run();

  private:
    // to hyprwbd, if it's there
    void connect();
    void disconnected();
    // gets the usage again
    void                             refresh();
    void                             quit(int exitCode);

    SP<Hyprtoolkit::IBackend>        m_backend;
    SP<Hyprtoolkit::CRepeatingTimer> m_refreshTimer;
    UP<CClient>                      m_client;
    UP<CWellbeing>                   m_window;

    // of the client, while connected
    eView m_view = VIEW_DAY;

    int   m_clientFd = -1;
    int   m_exitCode = 0;

    struct {
        Hyprutils::Signal::CHyprSignalListener closed;
        Hyprutils::Signal::CHyprSignalListener rangeChanged;
        Hyprutils::Signal::CHyprSignalListener reminderChanged;
        Hyprutils::Signal::CHyprSignalListener reminderTest;
        Hyprutils::Signal::CHyprSignalListener volume;
    } m_listeners;
};
