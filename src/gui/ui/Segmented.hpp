#pragma once

#include "../../common/Memory.hpp"

#include <functional>
#include <string>
#include <vector>

namespace Hyprtoolkit {
    class CButtonElement;
    class CRowLayoutElement;
    class IElement;
}

// buttons next to each other, one of which is picked
class CSegmented {
  public:
    // every button is as wide, onSelected gets the index of the option
    CSegmented(std::vector<std::string>&& options, double buttonWidth, size_t selected, std::function<void(size_t)>&& onSelected);
    ~CSegmented() = default;

    CSegmented(const CSegmented&) = delete;
    CSegmented(CSegmented&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    // without onSelected, e.g. when it's picked some other way
    void setSelected(size_t index);

  private:
    void                                         select(size_t index);

    SP<Hyprtoolkit::CRowLayoutElement>           m_row;
    std::vector<SP<Hyprtoolkit::CButtonElement>> m_buttons;
    std::function<void(size_t)>                  m_onSelected;

    size_t                                       m_selected = 0;
};
