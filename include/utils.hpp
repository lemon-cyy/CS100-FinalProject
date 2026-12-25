#pragma once

#include <raylib.h>
#include <cstdint>

inline constexpr int SCREEN_WIDTH = 1024;
inline constexpr int SCREEN_HEIGHT = 600;
inline constexpr int TICKS_PER_SECOND = 60;
inline constexpr float FIXED_STEP = 1.0f / TICKS_PER_SECOND;
inline constexpr std::uint32_t DEFAULT_SEED = 2009;

constexpr float TicksToSeconds(int ticks) { return ticks * FIXED_STEP; }
constexpr int SecondsToTicks(float seconds) { return static_cast<int>(seconds * TICKS_PER_SECOND + 0.5f); }

enum class LevelStatus { ONGOING, VICTORY, DEFEAT };
enum class KeyCode {
    MOUSE_LEFT, MOUSE_RIGHT, MOUSE_MIDDLE, LEFT, RIGHT, UP, DOWN,
    ENTER, SPACE, ESCAPE, PAUSE, RESTART, ZOOM_IN, ZOOM_OUT, F1, F2, F3, F4, COUNT
};
enum class LayerID { STRUCTURE, PIG, BIRD };
