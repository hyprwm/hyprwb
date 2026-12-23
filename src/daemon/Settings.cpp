#include "Settings.hpp"

#include "../common/Paths.hpp"
#include "../common/Usage.hpp"

#include <hyprutils/state/KVStateFile.hpp>

#include <format>
#include <unordered_map>

using namespace Hyprutils::State;
using namespace std::chrono;

using Fields = std::unordered_map<std::string, std::string>;

/*
    A reminder is kept in reminder.<name> as
    enabled / sound: 0 or 1
    interval / duration: seconds

    and the sound in sound as
    volume: percent
*/

constexpr const char* SOUND_KEY = "sound";

static std::string    key(eReminderKind kind) {
    return std::format("reminder.{}", Reminders::name(kind));
}

static Fields serialize(const SReminderSettings& settings) {
    return {
        {"enabled", settings.enabled ? "1" : "0"},
        {"interval", std::to_string(settings.interval.count())},
        {"duration", std::to_string(settings.duration.count())},
        {"sound", settings.sound ? "1" : "0"},
    };
}

CSettings::CSettings(const std::filesystem::path& path) {
    Paths::createParent(path);
    m_file = makeUnique<CKVStateFile>(path);
}

CSettings::~CSettings() = default;

bool CSettings::good() const {
    return m_file->good();
}

SReminderSettings CSettings::reminder(eReminderKind kind) const {
    const auto DEFAULTS = Reminders::defaults(kind);
    const auto ENTRY    = m_file->get(key(kind));

    if (!ENTRY)
        return DEFAULTS;

    const auto NUMBER = [&ENTRY](const char* field) -> std::optional<uint32_t> {
        const auto VALUE = ENTRY->get(field);
        return VALUE ? parseUInt(*VALUE) : std::nullopt;
    };

    const auto ENABLED  = NUMBER("enabled");
    const auto INTERVAL = NUMBER("interval");
    const auto DURATION = NUMBER("duration");
    const auto SOUND    = NUMBER("sound");

    const auto SETTINGS = SReminderSettings{
        .enabled  = ENABLED ? *ENABLED != 0 : DEFAULTS.enabled,
        .interval = INTERVAL ? seconds{*INTERVAL} : DEFAULTS.interval,
        .duration = DURATION ? seconds{*DURATION} : DEFAULTS.duration,
        .sound    = SOUND ? *SOUND != 0 : DEFAULTS.sound,
    };

    // e.g. edited by hand
    return SETTINGS.valid() ? SETTINGS : DEFAULTS;
}

bool CSettings::setReminder(eReminderKind kind, const SReminderSettings& settings) {
    if (!settings.valid())
        return false;

    const auto KEY   = key(kind);
    const auto ENTRY = m_file->get(KEY);

    if (!ENTRY)
        return m_file->insert(KEY, serialize(settings));

    // every change is saved on its own, so only change what's different
    for (const auto& [field, value] : serialize(settings)) {
        if (ENTRY->get(field) == value)
            continue;

        if (!ENTRY->set(field, value))
            return false;
    }

    return true;
}

uint32_t CSettings::volume() const {
    const auto ENTRY  = m_file->get(SOUND_KEY);
    const auto VALUE  = ENTRY ? ENTRY->get("volume") : std::nullopt;
    const auto PARSED = VALUE ? parseUInt(*VALUE) : std::nullopt;

    if (!PARSED || *PARSED > Reminders::MAX_VOLUME)
        return Reminders::DEFAULT_VOLUME;

    return *PARSED;
}

bool CSettings::setVolume(uint32_t volume) {
    if (volume > Reminders::MAX_VOLUME)
        return false;

    const auto ENTRY = m_file->get(SOUND_KEY);
    if (!ENTRY)
        return m_file->insert(SOUND_KEY, {{"volume", std::to_string(volume)}});

    return ENTRY->set("volume", std::to_string(volume));
}
