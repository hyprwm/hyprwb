#include "Segmented.hpp"
#include "Layout.hpp"

#include <hyprtoolkit/element/Button.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>

using namespace Hyprtoolkit;

constexpr size_t GAP = 4;

CSegmented::CSegmented(std::vector<std::string>&& options, double buttonWidth, size_t selected, std::function<void(size_t)>&& onSelected) :
    m_onSelected(std::move(onSelected)), m_selected(selected) {
    m_row = CRowLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, Layout::TOP_BAR_HEIGHT}})->commence();

    for (size_t i = 0; i < options.size(); ++i) {
        const auto BUTTON = CButtonBuilder::begin()
                                ->label(std::move(options[i]))
                                ->markup(false)
                                ->accent(i == m_selected)
                                ->onMainClick([this, i](SP<CButtonElement>) { select(i); })
                                ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_PERCENT, {buttonWidth, 1.0}})
                                ->commence();

        m_buttons.emplace_back(BUTTON);
        m_row->addChild(BUTTON);
    }
}

SP<IElement> CSegmented::element() const {
    return m_row;
}

void CSegmented::setSelected(size_t index) {
    if (index == m_selected)
        return;

    m_buttons[m_selected]->rebuild()->accent(false)->commence();
    m_buttons[index]->rebuild()->accent(true)->commence();
    m_selected = index;
}

void CSegmented::select(size_t index) {
    if (index == m_selected)
        return;

    setSelected(index);
    m_onSelected(index);
}
