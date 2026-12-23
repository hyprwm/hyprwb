#pragma once

#include "../common/Memory.hpp"

#include <hyprutils/signal/Signal.hpp>

#include <string>

namespace Hyprtoolkit {
    class IBackend;
    class IForeignToplevel;
    class IForeignToplevelWatcher;
}

/*
    Follows which app is focused.
*/
class CFocus {
  public:
    CFocus(const SP<Hyprtoolkit::IBackend>& backend);
    ~CFocus();

    // false if the compositor doesn't tell
    bool good() const;

    // "" for none, or no app id
    const std::string& appId() const;

    struct {
        // a different app is focused
        Hyprutils::Signal::CSignalT<std::string> changed;
    } m_events;

  private:
    void                                     onAdded(const SP<Hyprtoolkit::IForeignToplevel>& toplevel);
    void                                     onChanged(const SP<Hyprtoolkit::IForeignToplevel>& toplevel);
    void                                     onClosed(const SP<Hyprtoolkit::IForeignToplevel>& toplevel);
    void                                     update();

    SP<Hyprtoolkit::IForeignToplevelWatcher> m_watcher;
    WP<Hyprtoolkit::IForeignToplevel>        m_focused;
    std::string                              m_appId;
};
