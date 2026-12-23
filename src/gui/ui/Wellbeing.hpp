#pragma once

#include "../../common/Memory.hpp"
#include "../../common/Usage.hpp"
#include "../View.hpp"

#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

#include <chrono>
#include <cstdint>
#include <utility>

namespace Hyprtoolkit {
    namespace Input {
        struct SKeyboardKeyEvent;
    }

    class CButtonElement;
    class IElement;
    class CColumnLayoutElement;
    class CTextElement;
    class IBackend;
    class IWindow;
}

class CAppList;
class CRemindersPage;
class CBarChart;
class CSegmented;

// the window, with the usage of a day or a week
class CWellbeing {
  public:
    CWellbeing(SP<Hyprtoolkit::IBackend> backend, eView view);
    ~CWellbeing();

    CWellbeing(const CWellbeing&) = delete;
    CWellbeing(CWellbeing&&)      = delete;

    // false if there is no window
    bool open();

    // the days it needs the usage of, inclusive
    std::pair<std::chrono::year_month_day, std::chrono::year_month_day> range() const;

    void                                                                setUsage(UsageDays&& days);
    const UP<CRemindersPage>&                                           reminders() const;
    // shows that there's no hyprwbd otherwise
    void setConnected(bool connected);

    struct {
        // the user wants out
        Hyprutils::Signal::CSignalT<> closed;
        // range() is different, the usage has to be gotten again
        Hyprutils::Signal::CSignalT<> rangeChanged;
    } m_events;

  private:
    void buildTopBar();
    void buildNavigation();
    void buildContent();

    void setView(eView view);
    // a day or a week back or forward
    void go(int direction);
    void showDay(const std::chrono::year_month_day& day);
    bool onKey(const Hyprtoolkit::Input::SKeyboardKeyEvent& event);

    // with what's selected
    void update();
    void updateDay(const std::chrono::year_month_day& today);
    void updateWeek(const std::chrono::year_month_day& today);
    // what's shown for the view, and whether hyprwbd is there
    void                                  updateVisibility();

    WP<Hyprtoolkit::IBackend>             m_backend;
    SP<Hyprtoolkit::IWindow>              m_window;
    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    SP<Hyprtoolkit::CColumnLayoutElement> m_content;
    UP<CSegmented>                        m_views;
    SP<Hyprtoolkit::CButtonElement>       m_previous;
    SP<Hyprtoolkit::CButtonElement>       m_next;
    SP<Hyprtoolkit::CTextElement>         m_title;
    SP<Hyprtoolkit::CTextElement>         m_caption;
    SP<Hyprtoolkit::CTextElement>         m_headline;
    SP<Hyprtoolkit::CTextElement>         m_subtitle;
    SP<Hyprtoolkit::CTextElement>         m_footer;
    SP<Hyprtoolkit::CTextElement>         m_missing;
    UP<CBarChart>                         m_dayChart;
    UP<CBarChart>                         m_weekChart;
    SP<Hyprtoolkit::CTextElement>         m_appsTitle;
    UP<CAppList>                          m_apps;
    SP<Hyprtoolkit::IElement>             m_navigation;
    UP<CRemindersPage>                    m_reminders;

    eView                                 m_view      = VIEW_DAY;
    bool                                  m_connected = true;
    // in the week view, its week is shown
    std::chrono::year_month_day m_day;
    UsageDays                   m_usage;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
    } m_listeners;
};
