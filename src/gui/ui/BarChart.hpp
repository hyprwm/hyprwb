#pragma once

#include "../../common/Memory.hpp"

#include <functional>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    class IBackend;
    class IElement;
    class CColumnLayoutElement;
    class CRectangleElement;
    class CRowLayoutElement;
    class CTextElement;
}

struct SBar {
    // seconds, stacked with idle on top
    uint32_t    active = 0;
    uint32_t    idle   = 0;

    std::string tooltip;
};

// bars next to each other, with labels under them
class CBarChart {
  public:
    // a label under every bar, empty ones for none. onClicked gets the index of the bar, if set
    CBarChart(SP<Hyprtoolkit::IBackend> backend, std::vector<std::string>&& labels, std::function<void(size_t)>&& onClicked = {});
    ~CBarChart() = default;

    CBarChart(const CBarChart&) = delete;
    CBarChart(CBarChart&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    // as many as there are labels. The tallest bar is at least scale tall
    void setBars(std::vector<SBar>&& bars, uint32_t scale);

  private:
    struct SColumn {
        SP<Hyprtoolkit::CColumnLayoutElement> column;
        SP<Hyprtoolkit::CRectangleElement>    active;
        SP<Hyprtoolkit::CRectangleElement>    idle;
    };

    // top rounds its top corners
    void                                  resizeBar(const SP<Hyprtoolkit::CRectangleElement>& bar, double height, bool top);

    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
    std::vector<SColumn>                  m_columns;
};
