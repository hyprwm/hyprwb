#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>

/*
    Plays the reminder sound from the freedesktop sound theme.
*/
class CSound {
  public:
    CSound();

    // false if there's no player or no sound
    bool available() const;
    // in percent
    void play(uint32_t volume) const;

  private:
    std::optional<std::filesystem::path> m_player;
    std::optional<std::filesystem::path> m_sound;
};
