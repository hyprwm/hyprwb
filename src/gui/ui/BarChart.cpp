#include "BarChart.hpp"
#include "Layout.hpp"

#include "../Format.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Null.hpp>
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
constexpr double MIN_BAR_HEIGHT = 1.0;

// inside the card
constexpr double CARD_PADDING = 14;
// left of the plot
constexpr double Y_AXIS_WIDTH = 40;
// a y label is centered on its line in a box this tall
constexpr double    Y_LABEL_HEIGHT = 16;

constexpr float     GRID_ALPHA     = 0.08F;
constexpr float     BASELINE_ALPHA = 0.25F;

constexpr size_t    AVERAGE_DASHES    = 48;
constexpr double    AVERAGE_DASH      = 0.012;
constexpr double    AVERAGE_THICKNESS = 2;
constexpr float     AVERAGE_ALPHA     = 0.7F;

static SCornerRadii topCorners(int radius) {
    return {.topLeft = radius, .topRight = radius, .bottomRight = 0, .bottomLeft = 0};
}

static colorFn textColor(const WP<IBackend>& backend, float alpha) {
    return [backend, alpha] {
        auto color = backend->getPalette()->m_colors.text;
        color.a    = alpha;
        return color;
    };
}

// a child that's placed by hand, from the top left of its parent
static void place(const SP<IElement>& element, const Hyprutils::Math::Vector2D& at) {
    element->setPositionMode(IElement::HT_POSITION_ABSOLUTE);
    element->setAbsolutePosition(at);
}

CBarChart::CBarChart(SP<IBackend> backend, std::vector<std::string>&& labels, std::function<void(size_t)>&& onClicked) : m_backend(backend) {
    const auto WEAK  = m_backend;
    const auto COUNT = labels.size();

    m_yLabels = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {Y_AXIS_WIDTH, Layout::CHART_HEIGHT}})->commence();

    const auto TOP = CRowLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, Layout::CHART_HEIGHT}})->commence();
    TOP->addChild(m_yLabels);
    TOP->addChild(makePlot(onClicked, COUNT));

    // under the plot, not the axis
    const auto BOTTOM = CRowLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    BOTTOM->addChild(CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {Y_AXIS_WIDTH, 1.0}})->commence());
    BOTTOM->addChild(makeLabels(std::move(labels)));

    const auto INSIDE = CColumnLayoutBuilder::begin()->gap(Layout::SMALL_GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    INSIDE->setMargin(CARD_PADDING);
    INSIDE->addChild(TOP);
    INSIDE->addChild(BOTTOM);

    m_card = CRectangleBuilder::begin()
                 ->color([WEAK] { return WEAK->getPalette()->m_colors.base; })
                 ->borderColor([WEAK] { return WEAK->getPalette()->m_colors.alternateBase; })
                 ->borderThickness(1)
                 ->rounding(backend->getPalette()->m_vars.bigRounding)
                 ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})
                 ->commence();
    m_card->addChild(INSIDE);
}

SP<IElement> CBarChart::makePlot(const std::function<void(size_t)>& onClicked, size_t count) {
    const auto WEAK  = m_backend;
    const auto WIDTH = 1.0 / sc<double>(count);

    // takes what the axis leaves
    const auto PLOT = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {0.0, Layout::CHART_HEIGHT}})->commence();
    PLOT->setGrow(true, false);

    m_grid = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})->commence();
    place(m_grid, {0.0, 0.0});

    const auto BARS = CRowLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})->commence();
    place(BARS, {0.0, 0.0});

    const auto SHARED = makeShared<std::function<void(size_t)>>(onClicked);

    for (size_t i = 0; i < count; ++i) {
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

        if (*SHARED) {
            column.column->setReceivesMouse(true);
            column.column->setPointerShape(HT_POINTER_POINTER);
            column.column->setMouseButton([SHARED, i](Input::eMouseButton button, bool down) {
                if (button == Input::MOUSE_BUTTON_LEFT && !down)
                    (*SHARED)(i);
            });
        }

        BARS->addChild(column.column);
        m_columns.emplace_back(std::move(column));
    }

    // the grid under the bars, the average over them
    PLOT->addChild(m_grid);
    PLOT->addChild(BARS);
    PLOT->addChild(makeAverage());

    return PLOT;
}

SP<IElement> CBarChart::makeLabels(std::vector<std::string>&& labels) {
    const auto WIDTH = 1.0 / sc<double>(labels.size());

    const auto ROW = CRowLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_AUTO, {0.0, 1.0}})->commence();
    ROW->setGrow(true, false);

    for (auto& label : labels) {
        // centered under its bar
        const auto COLUMN =
            CColumnLayoutBuilder::begin()->align(HT_LAYOUT_ALIGN_CENTER)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {WIDTH, 1.0}})->commence();
        COLUMN->addChild(CTextBuilder::begin()->text(std::move(label))->markup(false)->fontSize(CFontSize{CFontSize::HT_FONT_SMALL})->color(textColor(m_backend, 1.F))->commence());
        ROW->addChild(COLUMN);
    }

    return ROW;
}

SP<IElement> CBarChart::makeAverage() {
    m_average = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, AVERAGE_THICKNESS}})->commence();
    place(m_average, {0.0, 0.0});
    m_average->setVisible(false);

    const auto DASHES =
        CRowLayoutBuilder::begin()->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1.0, 1.0}})->commence();

    for (size_t i = 0; i < AVERAGE_DASHES; ++i) {
        DASHES->addChild(CRectangleBuilder::begin()
                             ->color(textColor(m_backend, AVERAGE_ALPHA))
                             ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {AVERAGE_DASH, 1.0}})
                             ->commence());
    }

    m_average->addChild(DASHES);
    return m_average;
}

SP<IElement> CBarChart::element() const {
    return m_card;
}

double CBarChart::heightOf(uint32_t seconds) const {
    if (m_scale.top == 0)
        return 0;

    return Layout::CHART_HEIGHT * std::min(seconds, m_scale.top) / m_scale.top;
}

void CBarChart::setBars(std::vector<SBar>&& bars, const SScale& scale, std::optional<uint32_t> average) {
    if (scale != m_scale)
        setScale(scale);

    for (size_t i = 0; i < m_columns.size(); ++i) {
        const auto BAR    = i < bars.size() ? bars[i] : SBar{};
        const auto ACTIVE = heightOf(BAR.active);
        // on top of active, as far as the top goes
        const auto IDLE = heightOf(BAR.active + BAR.idle) - ACTIVE;

        resizeBar(m_columns[i].idle, IDLE, true);
        // the top is rounded, wherever it is
        resizeBar(m_columns[i].active, ACTIVE, IDLE < MIN_BAR_HEIGHT);

        m_columns[i].column->setTooltip(std::string{BAR.tooltip});
    }

    setAverage(average);
}

void CBarChart::setScale(const SScale& scale) {
    m_scale = scale;

    m_grid->clearChildren();
    m_yLabels->clearChildren();

    for (const auto TICK : scale.ticks()) {
        const auto Y = Layout::CHART_HEIGHT - heightOf(TICK);

        // the baseline is stronger, and over the bottom of the plot
        const auto LINE = CRectangleBuilder::begin()
                              ->color(textColor(m_backend, TICK == 0 ? BASELINE_ALPHA : GRID_ALPHA))
                              ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, 1.0}})
                              ->commence();
        place(LINE, {0.0, std::min(Y, Layout::CHART_HEIGHT - 1.0)});
        m_grid->addChild(LINE);

        const auto LABEL = CColumnLayoutBuilder::begin()
                               ->justify(HT_LAYOUT_JUSTIFY_CENTER)
                               ->align(HT_LAYOUT_ALIGN_END)
                               ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {Y_AXIS_WIDTH - Layout::SMALL_GAP, Y_LABEL_HEIGHT}})
                               ->commence();
        LABEL->addChild(CTextBuilder::begin()
                            ->text(TICK == 0 ? "0" : Format::duration(TICK))
                            ->markup(false)
                            ->fontSize(CFontSize{CFontSize::HT_FONT_SMALL})
                            ->color(textColor(m_backend, 0.7F))
                            ->commence());
        place(LABEL, {0.0, Y - Y_LABEL_HEIGHT / 2.0});
        m_yLabels->addChild(LABEL);
    }
}

void CBarChart::setAverage(std::optional<uint32_t> average) {
    m_average->setVisible(average.has_value());

    if (!average)
        return;

    place(m_average, {0.0, Layout::CHART_HEIGHT - heightOf(*average) - AVERAGE_THICKNESS / 2.0});
}

void CBarChart::resizeBar(const SP<CRectangleElement>& bar, double height, bool top) {
    bar->setVisible(height >= MIN_BAR_HEIGHT);

    if (height < MIN_BAR_HEIGHT)
        return;

    // it can't be rounder than it's tall
    const auto RADIUS = top ? sc<int>(std::min(Layout::BAR_ROUNDING, height / 2.0)) : 0;

    bar->rebuild()->rounding(topCorners(RADIUS))->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {BAR_WIDTH, height}})->commence();
}
