#pragma once

#include "../../common/Memory.hpp"
#include "../Scale.hpp"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    class IBackend;
    class IElement;
    class CColumnLayoutElement;
    class CNullElement;
    class CRectangleElement;
}

struct SBar {
    // seconds, stacked with idle on top
    uint32_t    active = 0;
    uint32_t    idle   = 0;

    std::string tooltip;
};

// bars next to each other on a card, with a grid, the y axis on the left and labels under them
class CBarChart {
  public:
    // a label under every bar, empty ones for none. onClicked gets the index of the bar, if set
    CBarChart(SP<Hyprtoolkit::IBackend> backend, std::vector<std::string>&& labels, std::function<void(size_t)>&& onClicked = {});
    ~CBarChart() = default;

    CBarChart(const CBarChart&) = delete;
    CBarChart(CBarChart&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    // as many as there are labels. The average is drawn as a dashed line, if there is one
    void setBars(std::vector<SBar>&& bars, const SScale& scale, std::optional<uint32_t> average = std::nullopt);

  private:
    struct SColumn {
        SP<Hyprtoolkit::CColumnLayoutElement> column;
        SP<Hyprtoolkit::CRectangleElement>    active;
        SP<Hyprtoolkit::CRectangleElement>    idle;
    };

    SP<Hyprtoolkit::IElement> makePlot(const std::function<void(size_t)>& onClicked, size_t count);
    SP<Hyprtoolkit::IElement> makeLabels(std::vector<std::string>&& labels);
    SP<Hyprtoolkit::IElement> makeAverage();

    // the grid and the y axis
    void setScale(const SScale& scale);
    void setAverage(std::optional<uint32_t> average);
    // top rounds its top corners
    void resizeBar(const SP<Hyprtoolkit::CRectangleElement>& bar, double height, bool top);

    // from the top of the plot
    double                             heightOf(uint32_t seconds) const;

    WP<Hyprtoolkit::IBackend>          m_backend;

    SP<Hyprtoolkit::CRectangleElement> m_card;
    SP<Hyprtoolkit::CNullElement>      m_grid;
    SP<Hyprtoolkit::CNullElement>      m_yLabels;
    SP<Hyprtoolkit::CNullElement>      m_average;
    std::vector<SColumn>               m_columns;

    SScale                             m_scale;
};
