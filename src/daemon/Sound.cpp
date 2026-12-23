#include "Sound.hpp"

#include "../common/Logger.hpp"
#include "../common/Paths.hpp"
#include "../common/Reminders.hpp"

#include <hyprutils/os/Process.hpp>

#include <array>
#include <format>

// the first found is used
constexpr std::array<const char*, 2> PLAYERS = {"pw-play", "paplay"};
constexpr std::array<const char*, 2> SOUNDS  = {"sounds/freedesktop/stereo/complete.oga", "sounds/freedesktop/stereo/bell.oga"};

CSound::CSound() {
    for (const auto PLAYER : PLAYERS) {
        if ((m_player = Paths::executable(PLAYER)))
            break;
    }

    for (const auto SOUND : SOUNDS) {
        if ((m_sound = Paths::data(SOUND)))
            break;
    }
}

bool CSound::available() const {
    return m_player && m_sound;
}

void CSound::play(uint32_t volume) const {
    if (!available()) {
        g_logger->log(LOG_WARN, "Can't play a sound, there's no pw-play or paplay, or no freedesktop sound theme");
        return;
    }

    // pw-play takes 0 to 1, paplay 0 to 65536
    const auto              AMPLITUDE = Reminders::amplitude(volume);
    const auto              VOLUME    = m_player->filename() == "paplay" ? std::format("--volume={}", sc<int>(AMPLITUDE * 65536)) : std::format("--volume={:.4f}", AMPLITUDE);

    Hyprutils::OS::CProcess player{m_player->string(), {VOLUME, m_sound->string()}};
    if (!player.runAsync())
        g_logger->log(LOG_ERR, "Couldn't start {}", m_player->string());
}
