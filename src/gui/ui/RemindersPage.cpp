#include "RemindersPage.hpp"
#include "Layout.hpp"

#include "../ReminderChoices.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Button.hpp>
#include <hyprtoolkit/element/Checkbox.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Combobox.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/element/Slider.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>

#include <cmath>
#include <ranges>

using namespace Hyprtoolkit;
using namespace std::chrono;

constexpr double COMBOBOX_WIDTH = 160;
constexpr double BUTTON_WIDTH   = 80;
constexpr double SLIDER_WIDTH   = 200;

struct STexts {
    const char* title;
    const char* explanation;
    const char* duration;
};

static STexts textsFor(eReminderKind kind) {
    switch (kind) {
        case REMINDER_BREAK: return {"Breaks", "Reminds you to step away from your computer now and then", "Break length"};
        case REMINDER_EYES: return {"Eye breaks", "Reminds you to look away from the screen now and then", "Look away for"};
    }

    return {"", "", ""};
}

static std::vector<std::string> labels(const std::vector<seconds>& values) {
    return values | std::views::transform([](seconds value) { return Reminders::describe(value); }) | std::ranges::to<std::vector>();
}

CRemindersPage::CRemindersPage(SP<IBackend> backend) : m_backend(backend) {
    m_layout = CColumnLayoutBuilder::begin()->gap(Layout::GAP * 2)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();

    m_warnings = makeText("");
    m_warnings->setVisible(false);
    m_layout->addChild(m_warnings);

    for (const auto KIND : REMINDER_KINDS) {
        m_layout->addChild(makeSection(KIND));
        setReminder(KIND, {.settings = Reminders::defaults(KIND), .nextIn = std::nullopt});
    }

    m_layout->addChild(makeSound());
}

CRemindersPage::~CRemindersPage() = default;

SP<IElement> CRemindersPage::element() const {
    return m_layout;
}

SP<CTextElement> CRemindersPage::makeText(std::string&& text, float scale) {
    return CTextBuilder::begin()
        ->text(std::move(text))
        ->markup(false)
        ->fontSize(CFontSize{CFontSize::HT_FONT_TEXT, scale})
        ->color([WEAK = m_backend] { return WEAK->getPalette()->m_colors.text; })
        ->commence();
}

SP<IElement> CRemindersPage::makeRow(std::string&& label, const SP<IElement>& control) {
    const auto ROW = CRowLayoutBuilder::begin()
                         ->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)
                         ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, Layout::TOP_BAR_HEIGHT}})
                         ->commence();
    ROW->addChild(makeText(std::move(label)));
    ROW->addChild(control);
    return ROW;
}

SP<IElement> CRemindersPage::makeSection(eReminderKind kind) {
    const auto TEXTS   = textsFor(kind);
    auto&      section = m_sections[kind];

    const auto SEND = [this, kind](auto&&...) { send(kind); };

    section.enabled = CCheckboxBuilder::begin()->onToggled(SEND)->commence();
    section.sound   = CCheckboxBuilder::begin()->onToggled(SEND)->commence();

    const auto COMBOBOX = [&SEND] {
        return CComboboxBuilder::begin()
            ->markup(false)
            ->onChanged(SEND)
            ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {COMBOBOX_WIDTH, Layout::TOP_BAR_HEIGHT}})
            ->commence();
    };

    section.interval = COMBOBOX();
    section.duration = COMBOBOX();
    section.status   = makeText("");

    const auto TEST = CButtonBuilder::begin()
                          ->label("Test")
                          ->markup(false)
                          ->onMainClick([this, kind](SP<CButtonElement>) { m_events.test.emit(kind); })
                          ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {BUTTON_WIDTH, Layout::TOP_BAR_HEIGHT}})
                          ->commence();

    const auto STATUS = CRowLayoutBuilder::begin()
                            ->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)
                            ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, Layout::TOP_BAR_HEIGHT}})
                            ->commence();
    STATUS->addChild(section.status);
    STATUS->addChild(TEST);

    section.details = CColumnLayoutBuilder::begin()->gap(Layout::SMALL_GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    section.details->addChild(makeRow("Remind me every", section.interval));
    section.details->addChild(makeRow(TEXTS.duration, section.duration));
    section.details->addChild(makeRow("Play a sound", section.sound));
    section.details->addChild(STATUS);

    const auto TITLES =
        CColumnLayoutBuilder::begin()->gap(Layout::SMALL_GAP)->align(HT_LAYOUT_ALIGN_START)->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    TITLES->addChild(CTextBuilder::begin()
                         ->text(TEXTS.title)
                         ->markup(false)
                         ->fontSize(CFontSize{CFontSize::HT_FONT_H3})
                         ->color([WEAK = m_backend] { return WEAK->getPalette()->m_colors.text; })
                         ->commence());
    TITLES->addChild(CTextBuilder::begin()
                         ->text(TEXTS.explanation)
                         ->markup(false)
                         ->fontSize(CFontSize{CFontSize::HT_FONT_SMALL})
                         ->color([WEAK = m_backend] { return WEAK->getPalette()->m_colors.text; })
                         ->commence());

    const auto HEADER =
        CRowLayoutBuilder::begin()->justify(HT_LAYOUT_JUSTIFY_SPACE_BETWEEN)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    HEADER->addChild(TITLES);
    HEADER->addChild(section.enabled);

    const auto SECTION = CColumnLayoutBuilder::begin()->gap(Layout::GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    SECTION->addChild(HEADER);
    SECTION->addChild(section.details);
    return SECTION;
}

SP<IElement> CRemindersPage::makeSound() {
    m_volume = CSliderBuilder::begin()
                   ->min(0)
                   ->max(Reminders::MAX_VOLUME)
                   ->val(Reminders::DEFAULT_VOLUME)
                   ->snapInt(true)
                   ->showLabel(true)
                   // once, it plays the sound at it
                   ->onReleased([this](SP<CSliderElement>, float value) { m_events.volume.emit(sc<uint32_t>(std::lround(value))); })
                   ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {SLIDER_WIDTH, Layout::TOP_BAR_HEIGHT}})
                   ->commence();

    const auto SECTION =
        CColumnLayoutBuilder::begin()->gap(Layout::GAP)->align(HT_LAYOUT_ALIGN_START)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1.0, 1.0}})->commence();
    SECTION->addChild(CTextBuilder::begin()
                          ->text("Sound")
                          ->markup(false)
                          ->fontSize(CFontSize{CFontSize::HT_FONT_H3})
                          ->color([WEAK = m_backend] { return WEAK->getPalette()->m_colors.text; })
                          ->commence());
    SECTION->addChild(makeRow("Volume", m_volume));
    return SECTION;
}

void CRemindersPage::setVolume(uint32_t volume) {
    // not from under the user
    if (!m_volume->sliding())
        m_volume->setValue(sc<float>(volume));
}

void CRemindersPage::setReminder(eReminderKind kind, const SReminderState& state) {
    auto& section = m_sections[kind];

    section.state    = state;
    section.received = steady_clock::now();

    section.enabled->setState(state.settings.enabled);
    section.sound->setState(state.settings.sound);
    section.details->setVisible(state.settings.enabled);

    const auto INTERVALS = ReminderChoices::choose(ReminderChoices::intervals(kind), state.settings.interval);
    const auto DURATIONS = ReminderChoices::choose(ReminderChoices::durations(kind), state.settings.duration);

    // only new items need a rebuild
    if (INTERVALS.values != section.intervals) {
        section.intervals = INTERVALS.values;
        section.interval->rebuild()->items(labels(INTERVALS.values))->currentItem(INTERVALS.current)->commence();
    } else
        section.interval->setCurrent(INTERVALS.current);

    if (DURATIONS.values != section.durations) {
        section.durations = DURATIONS.values;
        section.duration->rebuild()->items(labels(DURATIONS.values))->currentItem(DURATIONS.current)->commence();
    } else
        section.duration->setCurrent(DURATIONS.current);

    updateStatus(kind);
}

void CRemindersPage::setWarnings(std::vector<std::string>&& warnings) {
    std::string text;
    for (const auto& warning : warnings) {
        text += (text.empty() ? "" : "\n") + warning;
    }

    m_warnings->setText(text);
    m_warnings->setVisible(!text.empty());
}

void CRemindersPage::tick() {
    for (const auto KIND : REMINDER_KINDS) {
        updateStatus(KIND);
    }
}

void CRemindersPage::send(eReminderKind kind) {
    const auto& SECTION  = m_sections[kind];
    const auto  SETTINGS = SReminderSettings{
        .enabled  = SECTION.enabled->state(),
        .interval = SECTION.intervals.at(SECTION.interval->current()),
        .duration = SECTION.durations.at(SECTION.duration->current()),
        .sound    = SECTION.sound->state(),
    };

    // right away, the daemon says what it's doing soon
    SECTION.details->setVisible(SETTINGS.enabled);

    if (SETTINGS.valid())
        m_events.changed.emit(kind, SETTINGS);
}

void CRemindersPage::updateStatus(eReminderKind kind) {
    const auto& SECTION = m_sections[kind];
    SECTION.status->setText(ReminderChoices::status(SECTION.state, duration_cast<seconds>(steady_clock::now() - SECTION.received)));
}
