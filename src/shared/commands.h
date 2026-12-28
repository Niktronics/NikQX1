#pragma once
#include <cstdint>

enum class MOVE : uint8_t {
    NONE = 0,
    STANDING = 1,
    LIE_DOWN = 2,
    WAVE = 3,
    OCTOPUS = 4,
    PURRING = 5,
    SWIMMING = 6,
    PUSHUPS = 7,
    WALKING_F = 8,
    WALKING_B = 9,
    ROTATION_CW = 10,
    ROTATION_ACW = 11,
    CLIMBING_F = 12,
    WALKING_F_FAST = 13,
    WALKING_B_FAST = 14,
    HAPPY_DANCE = 15,
    CURIOUS_TILT = 16,
    FORCE_STOP = 99,
    NO_COMMAND = 255
};

inline bool isValidCommand(int cmd) {
    return (cmd >= 0 && cmd <= 11) || (cmd >= 13 && cmd <= 16) || cmd == static_cast<int>(MOVE::FORCE_STOP);
}
