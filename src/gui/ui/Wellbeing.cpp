#include "Wellbeing.hpp"
#include "AppList.hpp"
#include "BarChart.hpp"
#include "RemindersPage.hpp"
#include "Layout.hpp"
#include "Segmented.hpp"

#include "../Format.hpp"
#include "../Scale.hpp"
#include "../Stats.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/core/Input.hpp>
#include <hyprtoolkit/element/Button.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/element/ScrollArea.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/system/Icons.hpp>
#include <hyprtoolkit/window/Window.hpp>

#include <algorithm>
#include <format>

#include <xkbcommon/xkbcommon-keysyms.h>

using namespace Hyprtoolkit;
using namespace std::chrono;

constexpr double      VIEW_BUTTON_WIDTH = 80;
constexpr float       HEADLINE_SCALE    = 2.F;
constexpr uint32_t    HOUR              = 3600;
constexpr size_t      DAYS_IN_WEEK      = 7;

constexpr const char* MISSING_TEXT = "hyprwbd isn't running, so there's nothing to show.\nStart it, and it'll count from then on.";

static year_month_day today() {
    return year_month_day{floor<days>(current_zone()->to_local(system_clock::now()))};
}

static std::vector<std::string> hourLabels() {
    std::vector<std::string> labels(HOURS_IN_DAY);

    for (size_t i = 0; i < HOURS_IN_DAY; i += 6) {
        labels[i] = std::to_string(i);
    }

    return labels;
}

static std::vector<std::string> weekdayLabels() {
    return {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
}

static std::string split(const SDayUsage& usage) {
    return std::format("{} active · {} idle", Format::duration(usage.active()), Format::duration(usage.idle()));
}

CWellbeing::CWellbeing(SP<IBackend> backend, eView view) : m_backend(backend), m_view(view), m_day(today()) {
    m_window = CWindowBuilder::begin()->appTitle("Wellbeing")->appClass("hyprwb")->preferredSize(Layout::WINDOW_SIZE)->minSize(Layout::MIN_WINDOW_SIZE)->commence();

    if (!m_window)
        return;

    const auto WEAK       = WP<IBackend>{backend};
    const auto BACKGROUND = CRectangleBuilder::begin()
                                ->color([WEAK] { return WEAK->getPalette()->m_colors.background; })
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                                ->commence();

    m_layout = CColumnLayoutBuilder::begin()
                   ->gap(Layout::GAP)
                   ->align(HT_LAYOUT_ALIGN_CENTER)
                   ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})
                   ->commence();
    m_layout->setMargin(Layout::MARGIN);

    buildTopBar();
    buildNavigation();
    buildContent();

    update();

    m_window->setKeyFilter([this](const Input::SKeyboardKeyEvent& event) { return onKey(event); });

    m_listeners.closeRequest = m_window->m_events.closeRequest.listen([this] { m_events.closed.emit(); });

    m_window->m_rootElement->addChild(BACKGROUND);
    m_window->m_rootElement->addChild(m_layout);
}

CWellbeing::~CWellbeing() {
    if (m_window)
        m_window->close();
}

bool CWellbeing::open() {
    if (!m_window)
        return false;

    m_window->open();
    return true;
}

void CWellbeing::buildTopBar() {
    m_views = makeUnique<CSegmented>(std::vector<std::string>{"Day", "Week", "Reminders"}, VIEW_BUTTON_WIDTH, m_view, [this](size_t view) { setView(sc<eView>(view)); });
    m_layout->addChild(m_views->element());
}

void CWellbeing::buildNavigation() {
    const auto BACKEND = m_backend.lock();

    const auto ARROW = [&](const char* iconName, std::string&& label, int direction) {
        const auto ICON = BACKEND->systemIcons()->lookupIcon(iconName);

        auto       builder = CButtonBuilder::begin()
                                 ->label(std::move(label))
                                 ->markup(false)
                                 ->onMainClick([this, direction](SP<CButtonElement>) { go(direction); })
                                 ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {Layout::NAV_WIDTH, Layout::TOP_BAR_HEIGHT}});

        if (ICON->exists())
            builder->icon(ICON);

        return builder->commence();
    };

    m_previous = ARROW("go-previous-symbolic", "‹", -1);
    m_next     = ARROW("go-next-symbolic", "›", 1);

    m_title = CTextBuilder::begin()
                  ->markup(false)
                  ->align(HT_FONT_ALIGN_CENTER)
                  ->fontSize(CFontSize{CFontSize::HT_FONT_H3})
                  ->color([WEAK = m_backend] { return WEAK->getPalette()->m_colors.text; })
                  ->commence();

    const auto ROW = CRowLayoutBuilder::begin()
                         ->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)
                         ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, Layout::TOP_BAR_HEIGHT}})
                         ->commence();
    ROW->addChild(m_previous);
    ROW->addChild(m_title);
    ROW->addChild(m_next);

    m_navigation = ROW;
    m_layout->addChild(ROW);
}

void CWellbeing::buildContent() {
    const auto BACKEND = m_backend.lock();
    const auto TEXT    = [WEAK = m_backend](CFontSize&& size) {
        return CTextBuilder::begin()
            ->markup(false)
            ->align(HT_FONT_ALIGN_CENTER)
            ->fontSize(std::move(size))
            ->color([WEAK] { return WEAK->getPalette()->m_colors.text; })
            ->commence();
    };

    m_caption  = TEXT(CFontSize{CFontSize::HT_FONT_TEXT});
    m_headline = TEXT(CFontSize{CFontSize::HT_FONT_H1, HEADLINE_SCALE});
    m_subtitle = TEXT(CFontSize{CFontSize::HT_FONT_TEXT});
    m_footer   = TEXT(CFontSize{CFontSize::HT_FONT_TEXT});
    m_missing  = TEXT(CFontSize{CFontSize::HT_FONT_TEXT});
    m_missing->setText(MISSING_TEXT);
    m_missing->setVisible(false);

    m_appsTitle = TEXT(CFontSize{CFontSize::HT_FONT_H3});
    m_appsTitle->setText("Most used");
    m_apps = makeUnique<CAppList>(BACKEND);

    m_dayChart  = makeUnique<CBarChart>(BACKEND, hourLabels());
    m_weekChart = makeUnique<CBarChart>(BACKEND, weekdayLabels(), [this](size_t day) {
        m_views->setSelected(VIEW_DAY);
        m_view = VIEW_DAY;
        showDay(sys_days{Stats::weekStart(m_day)} + days{day});
    });

    // takes what's left under the navigation
    m_content = CColumnLayoutBuilder::begin()
                    ->gap(Layout::SMALL_GAP)
                    ->align(HT_LAYOUT_ALIGN_CENTER)
                    ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, 0.0}})
                    ->commence();
    m_content->setGrow(true);

    // only the apps scroll, the rest stays where it is
    const auto APPS = CScrollAreaBuilder::begin()->scrollY(true)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, 0.0}})->commence();
    APPS->setGrow(true);
    APPS->addChild(m_apps->element());

    const auto SPACER   = CColumnLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, Layout::GAP}})->commence();
    const auto SPACER_2 = CColumnLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, Layout::GAP}})->commence();

    m_content->addChild(m_caption);
    m_content->addChild(m_headline);
    m_content->addChild(m_subtitle);
    m_content->addChild(SPACER);
    m_content->addChild(m_dayChart->element());
    m_content->addChild(m_weekChart->element());
    m_content->addChild(m_footer);
    m_content->addChild(SPACER_2);
    m_content->addChild(m_appsTitle);
    m_content->addChild(APPS);

    m_reminders = makeUnique<CRemindersPage>(BACKEND);

    m_layout->addChild(m_content);
    m_layout->addChild(m_reminders->element());
    m_layout->addChild(m_missing);
}

std::pair<year_month_day, year_month_day> CWellbeing::range() const {
    // the week before is for comparing
    const auto MONDAY = sys_days{Stats::weekStart(m_day)};
    return {MONDAY - weeks{1}, MONDAY + days{DAYS_IN_WEEK - 1}};
}

void CWellbeing::setUsage(UsageDays&& days) {
    m_usage = std::move(days);
    update();
}

const UP<CRemindersPage>& CWellbeing::reminders() const {
    return m_reminders;
}

void CWellbeing::setConnected(bool connected) {
    m_connected = connected;
    updateVisibility();
}

void CWellbeing::updateVisibility() {
    const bool USAGE = m_view != VIEW_REMINDERS;

    m_navigation->setVisible(USAGE);
    m_content->setVisible(m_connected && USAGE);
    m_reminders->element()->setVisible(m_connected && !USAGE);
    m_missing->setVisible(!m_connected);
}

void CWellbeing::setView(eView view) {
    m_view = view;

    // it's still the same week
    update();
}

void CWellbeing::go(int direction) {
    // nothing to go through
    if (m_view == VIEW_REMINDERS)
        return;

    const auto STEP = m_view == VIEW_DAY ? days{1} : days{DAYS_IN_WEEK};
    auto       day  = sys_days{m_day} + STEP * direction;

    // there's nothing in the future
    if (day > sys_days{today()})
        day = sys_days{today()};

    showDay(day);
}

void CWellbeing::showDay(const year_month_day& day) {
    const auto OLD_RANGE = range();

    m_day = day;
    update();

    if (range() != OLD_RANGE)
        m_events.rangeChanged.emit();
}

bool CWellbeing::onKey(const Input::SKeyboardKeyEvent& event) {
    if (!event.down)
        return false;

    if (event.xkbKeysym == XKB_KEY_Left) {
        go(-1);
        return true;
    }

    if (event.xkbKeysym == XKB_KEY_Right) {
        go(1);
        return true;
    }

    return false;
}

void CWellbeing::update() {
    updateVisibility();

    if (m_view == VIEW_REMINDERS)
        return;

    const auto TODAY = today();

    m_dayChart->element()->setVisible(m_view == VIEW_DAY);
    m_weekChart->element()->setVisible(m_view == VIEW_WEEK);

    if (m_view == VIEW_DAY)
        updateDay(TODAY);
    else
        updateWeek(TODAY);
}

void CWellbeing::updateDay(const year_month_day& today) {
    const auto IT    = m_usage.find(m_day);
    const auto USAGE = IT == m_usage.end() ? SDayUsage{} : IT->second;

    m_title->setText(Format::day(m_day, today));
    m_next->rebuild()->enabled(m_day != today)->commence();

    m_caption->setText("Screen time");
    m_headline->setText(Format::duration(USAGE.screenTime()));
    m_subtitle->setText(split(USAGE));

    if (USAGE.first && USAGE.last)
        m_footer->setText(std::format("First used at {} · Last used at {}", Format::minuteOfDay(*USAGE.first), Format::minuteOfDay(*USAGE.last)));
    else
        m_footer->setText("Not used");

    std::vector<SBar> bars;
    for (size_t i = 0; i < HOURS_IN_DAY; ++i) {
        const auto& h = USAGE.hours[i];
        bars.emplace_back(SBar{
            .active  = h.active,
            .idle    = h.idle,
            .tooltip = std::format("{:02}:00 – {:02}:00\n{} active · {} idle", i, (i + 1) % HOURS_IN_DAY, Format::duration(h.active), Format::duration(h.idle)),
        });
    }

    // a full hour is a full bar
    m_dayChart->setBars(std::move(bars), SScale{.top = HOUR, .step = HOUR / 2});
    m_apps->setApps(USAGE.apps);
}

void CWellbeing::updateWeek(const year_month_day& today) {
    const auto MONDAY      = Stats::weekStart(m_day);
    const auto SUNDAY      = year_month_day{sys_days{MONDAY} + days{DAYS_IN_WEEK - 1}};
    const auto LAST_MONDAY = year_month_day{sys_days{MONDAY} - weeks{1}};
    const auto LAST_SUNDAY = year_month_day{sys_days{MONDAY} - days{1}};

    const auto TOTAL        = Stats::total(m_usage, MONDAY, SUNDAY);
    const auto AVERAGE      = Stats::dailyAverage(m_usage, MONDAY, SUNDAY);
    const auto LAST_AVERAGE = Stats::dailyAverage(m_usage, LAST_MONDAY, LAST_SUNDAY);

    m_title->setText(Format::week(MONDAY, today));
    m_next->rebuild()->enabled(MONDAY != Stats::weekStart(today))->commence();

    m_caption->setText("Daily average");
    m_headline->setText(Format::duration(AVERAGE.value_or(0)));
    m_subtitle->setText(std::format("{} total · {}", Format::duration(TOTAL.screenTime()), split(TOTAL)));

    const auto CHANGE = AVERAGE && LAST_AVERAGE ? Stats::change(*LAST_AVERAGE, *AVERAGE) : std::nullopt;

    if (!CHANGE)
        m_footer->setText("");
    else if (*CHANGE == 0)
        m_footer->setText("Same as last week");
    else
        m_footer->setText(std::format("{}% {} than last week", std::abs(*CHANGE), *CHANGE > 0 ? "more" : "less"));

    std::vector<SBar> bars;
    for (size_t i = 0; i < DAYS_IN_WEEK; ++i) {
        const auto DAY   = year_month_day{sys_days{MONDAY} + days{i}};
        const auto IT    = m_usage.find(DAY);
        const auto USAGE = IT == m_usage.end() ? SDayUsage{} : IT->second;

        bars.emplace_back(SBar{
            .active  = USAGE.active(),
            .idle    = USAGE.idle(),
            .tooltip = std::format("{}\n{}", Format::day(DAY, today), Format::duration(USAGE.screenTime())),
        });
    }

    uint32_t most = AVERAGE.value_or(0);
    for (const auto& bar : bars) {
        most = std::max(most, bar.active + bar.idle);
    }

    // an hour at least, so a few minutes don't look like a lot
    m_weekChart->setBars(std::move(bars), Scale::fit(std::max(most, HOUR)), AVERAGE);
    m_apps->setApps(TOTAL.apps);
}
