#include "BarChart.hpp"
#include "Layout.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>

#include <algorithm>

using namespace Hyprtoolkit;

// of its column
constexpr double BAR_WIDTH = 0.6;
// idle is the active color, but faded
constexpr float IDLE_ALPHA = 0.4F;
// under it, a bar is too thin to see
constexpr double    MIN_BAR_HEIGHT = 1.0;

static SCornerRadii topCorners(int radius) {
    return {.topLeft = radius, .topRight = radius, .bottomRight = 0, .bottomLeft = 0};
}

CBarChart::CBarChart(SP<IBackend> backend, std::vector<std::string>&& labels, std::function<void(size_t)>&& onClicked) {
    const auto WEAK  = WP<IBackend>{backend};
    const auto WIDTH = 1.0 / sc<double>(labels.size());

    const auto BARS   = CRowLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, Layout::CHART_HEIGHT}})->commence();
    const auto LABELS = CRowLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();

    auto       shared = makeShared<std::function<void(size_t)>>(std::move(onClicked));

    for (size_t i = 0; i < labels.size(); ++i) {
        SColumn column;

        column.column = CColumnLayoutBuilder::begin()
                            ->justify(HT_LAYOUT_JUSTIFY_END)
                            ->align(HT_LAYOUT_ALIGN_CENTER)
                            ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {WIDTH, 1.0}})
                            ->commence();

        column.idle = CRectangleBuilder::begin()
                          ->color([WEAK] {
                              auto color = WEAK->getPalette()->m_colors.accent;
                              color.a    = IDLE_ALPHA;
                              return color;
                          })
                          ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {BAR_WIDTH, MIN_BAR_HEIGHT}})
                          ->commence();

        column.active = CRectangleBuilder::begin()
                            ->color([WEAK] { return WEAK->getPalette()->m_colors.accent; })
                            ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {BAR_WIDTH, MIN_BAR_HEIGHT}})
                            ->commence();

        column.idle->setVisible(false);
        column.active->setVisible(false);
        column.column->addChild(column.idle);
        column.column->addChild(column.active);

        if (*shared) {
            column.column->setReceivesMouse(true);
            column.column->setPointerShape(HT_POINTER_POINTER);
            column.column->setMouseButton([shared, i](Input::eMouseButton button, bool down) {
                if (button == Input::MOUSE_BUTTON_LEFT && !down)
                    (*shared)(i);
            });
        }

        BARS->addChild(column.column);

        // centered under its bar
        const auto LABEL =
            CColumnLayoutBuilder::begin()->align(HT_LAYOUT_ALIGN_CENTER)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {WIDTH, 1.0}})->commence();
        LABEL->addChild(CTextBuilder::begin()
                            ->text(std::move(labels[i]))
                            ->markup(false)
                            ->fontSize(CFontSize{CFontSize::HT_FONT_SMALL})
                            ->color([WEAK] { return WEAK->getPalette()->m_colors.text; })
                            ->commence());
        LABELS->addChild(LABEL);

        m_columns.emplace_back(std::move(column));
    }

    m_layout = CColumnLayoutBuilder::begin()->gap(Layout::SMALL_GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    m_layout->addChild(BARS);
    m_layout->addChild(LABELS);
}

SP<IElement> CBarChart::element() const {
    return m_layout;
}

void CBarChart::setBars(std::vector<SBar>&& bars, uint32_t scale) {
    for (const auto& bar : bars) {
        scale = std::max(scale, bar.active + bar.idle);
    }

    // nothing to show, but don't divide by it
    scale = std::max(scale, 1U);

    for (size_t i = 0; i < m_columns.size(); ++i) {
        const auto BAR    = i < bars.size() ? bars[i] : SBar{};
        const auto ACTIVE = Layout::CHART_HEIGHT * BAR.active / scale;
        const auto IDLE   = Layout::CHART_HEIGHT * BAR.idle / scale;

        resizeBar(m_columns[i].idle, IDLE, true);
        // the top is rounded, wherever it is
        resizeBar(m_columns[i].active, ACTIVE, IDLE < MIN_BAR_HEIGHT);

        m_columns[i].column->setTooltip(std::string{BAR.tooltip});
    }
}

void CBarChart::resizeBar(const SP<CRectangleElement>& bar, double height, bool top) {
    bar->setVisible(height >= MIN_BAR_HEIGHT);

    if (height < MIN_BAR_HEIGHT)
        return;

    // it can't be rounder than it's tall
    const auto RADIUS = top ? sc<int>(std::min(Layout::BAR_ROUNDING, height / 2.0)) : 0;

    bar->rebuild()->rounding(topCorners(RADIUS))->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {BAR_WIDTH, height}})->commence();
}
