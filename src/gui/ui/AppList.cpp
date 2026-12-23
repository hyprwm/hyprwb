#include "AppList.hpp"
#include "Layout.hpp"

#include "../Format.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Image.hpp>
#include <hyprtoolkit/element/Null.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/system/Icons.hpp>

#include <algorithm>
#include <format>
#include <ranges>
#include <span>

using namespace Hyprtoolkit;

constexpr size_t MAX_ROWS   = 6;
constexpr double ICON_SIZE  = 24;
constexpr double ROW_GAP    = 10;
constexpr double BAR_HEIGHT = 4;
// idle is the active color, but faded, like on the chart
constexpr float IDLE_ALPHA = 0.4F;

static bool     usedMore(const std::pair<std::string, SAppUsage>& a, const std::pair<std::string, SAppUsage>& b) {
    if (a.second.screenTime() != b.second.screenTime())
        return a.second.screenTime() > b.second.screenTime();

    return a.first < b.first;
}

CAppList::CAppList(SP<IBackend> backend) : m_backend(backend), m_entries(CDesktopEntries::defaultDirs()) {
    const auto TEXT = [WEAK = m_backend] {
        return CTextBuilder::begin()->markup(false)->fontSize(CFontSize{CFontSize::HT_FONT_TEXT})->color([WEAK] { return WEAK->getPalette()->m_colors.text; })->commence();
    };

    m_layout = CColumnLayoutBuilder::begin()->gap(Layout::GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();

    for (size_t i = 0; i < MAX_ROWS; ++i) {
        m_rows.emplace_back(makeRow());
        m_layout->addChild(m_rows.back().row);
    }

    m_more  = TEXT();
    m_empty = TEXT();
    m_empty->setText("No app data");

    m_layout->addChild(m_more);
    m_layout->addChild(m_empty);

    setApps({});
}

CAppList::~CAppList() = default;

SP<IElement> CAppList::element() const {
    return m_layout;
}

CAppList::SRow CAppList::makeRow() {
    const auto WEAK = m_backend;
    SRow       row;

    row.icon = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {ICON_SIZE, ICON_SIZE}})->commence();

    const auto TEXT = [WEAK] {
        return CTextBuilder::begin()->markup(false)->fontSize(CFontSize{CFontSize::HT_FONT_TEXT})->color([WEAK] { return WEAK->getPalette()->m_colors.text; })->commence();
    };

    row.name = TEXT();
    row.time = TEXT();

    const auto TOP =
        CRowLayoutBuilder::begin()->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    TOP->addChild(row.name);
    TOP->addChild(row.time);

    row.active = CRectangleBuilder::begin()
                     ->color([WEAK] { return WEAK->getPalette()->m_colors.accent; })
                     ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {0.0, BAR_HEIGHT}})
                     ->commence();

    row.idle = CRectangleBuilder::begin()
                   ->color([WEAK] {
                       auto color = WEAK->getPalette()->m_colors.accent;
                       color.a    = IDLE_ALPHA;
                       return color;
                   })
                   ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {0.0, BAR_HEIGHT}})
                   ->commence();

    const auto BAR = CRowLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, BAR_HEIGHT}})->commence();
    BAR->addChild(row.active);
    BAR->addChild(row.idle);

    // takes what the icon leaves
    const auto DETAILS = CColumnLayoutBuilder::begin()->gap(Layout::SMALL_GAP)->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_AUTO, {0.0, 1.0}})->commence();
    DETAILS->setGrow(true, false);
    DETAILS->addChild(TOP);
    DETAILS->addChild(BAR);

    row.row = CRowLayoutBuilder::begin()->gap(ROW_GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    row.row->addChild(row.icon);
    row.row->addChild(DETAILS);

    return row;
}

void CAppList::setApps(const std::map<std::string, SAppUsage>& apps) {
    std::vector<std::pair<std::string, SAppUsage>> sorted{apps.begin(), apps.end()};
    std::erase_if(sorted, [](const auto& app) { return app.second.screenTime() == 0; });
    std::ranges::sort(sorted, usedMore);

    const auto MOST = sorted.empty() ? 1U : std::max(sorted.front().second.screenTime(), 1U);

    for (size_t i = 0; i < m_rows.size(); ++i) {
        m_rows[i].row->setVisible(i < sorted.size());

        if (i < sorted.size())
            showApp(m_rows[i], sorted[i].first, sorted[i].second, MOST);
    }

    const auto REST = sorted.size() > m_rows.size() ? std::span{sorted}.subspan(m_rows.size()) : std::span<std::pair<std::string, SAppUsage>>{};
    SAppUsage  rest;
    for (const auto& [_, usage] : REST) {
        rest += usage;
    }

    m_more->setVisible(!REST.empty());
    m_more->setText(std::format("{} more {} · {}", REST.size(), REST.size() == 1 ? "app" : "apps", Format::duration(rest.screenTime())));

    m_empty->setVisible(sorted.empty());
}

void CAppList::showApp(SRow& row, const std::string& appId, const SAppUsage& usage, uint32_t most) {
    if (row.appId != appId) {
        row.appId = appId;
        row.name->setText(m_entries.find(appId).name);
        setIcon(row, appId);
    }

    row.time->setText(Format::duration(usage.screenTime()));

    const auto ACTIVE = sc<double>(usage.active) / most;
    const auto IDLE   = sc<double>(usage.idle) / most;

    row.active->setVisible(usage.active > 0);
    row.idle->setVisible(usage.idle > 0);
    row.active->rebuild()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {ACTIVE, BAR_HEIGHT}})->commence();
    row.idle->rebuild()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {IDLE, BAR_HEIGHT}})->commence();
}

void CAppList::setIcon(SRow& row, const std::string& appId) {
    row.icon->clearChildren();

    const auto BACKEND = m_backend.lock();
    const auto ENTRY   = m_entries.find(appId);
    const auto IMAGE   = CImageBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {ICON_SIZE, ICON_SIZE}});

    // some point right at a file
    if (ENTRY.icon.starts_with('/')) {
        row.icon->addChild(IMAGE->path(std::string{ENTRY.icon})->commence());
        return;
    }

    for (const auto& name : {ENTRY.icon, std::string{"application-x-executable"}}) {
        if (name.empty())
            continue;

        const auto ICON = BACKEND->systemIcons()->lookupIcon(name);
        if (!ICON->exists())
            continue;

        row.icon->addChild(IMAGE->icon(ICON)->commence());
        return;
    }
}
