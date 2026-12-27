#include "display_manager.h"
#include <Arduino.h>
#include "images/purring_face_bitmap.h"
#include "images/starred_face_bitmap.h"
#include "images/strong_muscles_bitmap.h"

constexpr uint32_t MENU_CHANGE_INTERVAL = 200;
constexpr uint32_t BITMAP_TIME = 4000;

constexpr int JOYSTICK_MAX = 4095;
constexpr int JOYSTICK_X_CENTER = 1767;
constexpr int JOYSTICK_Y_CENTER = 1788;
constexpr int JOYSTICK_DEAD_ZONE = 600;
constexpr int JOYSTICK_MENU_ZONE = 900;

constexpr struct {
    const char* name;
    MOVE command;
    const unsigned char* bitmap;
} PERFORMANCES[] = {
    {"Standing", MOVE::STANDING, nullptr},
    {"Lie Down", MOVE::LIE_DOWN, nullptr},
    {"Wave", MOVE::WAVE, BITMAP_STARRED_FACE},
    {"Octopus", MOVE::OCTOPUS, nullptr},
    {"Purring", MOVE::PURRING, BITMAP_PURRING_FACE},
    {"Swimming", MOVE::SWIMMING, nullptr},
    {"Pushups", MOVE::PUSHUPS, BITMAP_STRONG_MUSCLES}
};

constexpr int PERFORMANCES_COUNT = sizeof(PERFORMANCES) / sizeof(PERFORMANCES[0]);

void DisplayManager::init() {
    graphics.init();
}

void DisplayManager::loop() {
    const bool pressed = joystick.isPressed();
    const bool clicked = pressed && !previousPressed;
    previousPressed = pressed;

    if (currentScreen == SCREEN::STARTING && !graphics.drawStarting()) currentScreen = SCREEN::FACE;
    if (currentScreen == SCREEN::FACE && joystick.isLongPressed()) openMenu();
    if (currentScreen == SCREEN::MENU) updateMenu(clicked);
    if (currentScreen == SCREEN::FACE) updateFace();
}

void DisplayManager::openMenu() {
    currentScreen = SCREEN::MENU;
    graphics.drawMenu(PERFORMANCES[selected].name, selected, PERFORMANCES_COUNT);
}

void DisplayManager::updateMenu(bool clicked) {
    const int y = joystick.getY() - JOYSTICK_Y_CENTER;
    const int step = y < -JOYSTICK_MENU_ZONE ? -1 : y > JOYSTICK_MENU_ZONE ? 1 : 0;
    const int next = constrain(selected + step, 0, PERFORMANCES_COUNT - 1);

    if (next != selected && millis() - lastMenuChange >= MENU_CHANGE_INTERVAL) {
        selected = next;
        lastMenuChange = millis();
        openMenu();
    }

    if (!clicked) return;

    const auto& performance = PERFORMANCES[selected];
    pendingCommand = performance.command;
    lyingDown = pendingCommand == MOVE::LIE_DOWN;
    currentScreen = SCREEN::FACE;
    bitmapEnd = 0;
    if (performance.bitmap) {
        graphics.drawBitmap(performance.bitmap);
        bitmapEnd = millis() + BITMAP_TIME;
    }
}

void DisplayManager::updateFace() {
    if (millis() <= bitmapEnd) return;

    float side = joystick.getY() - JOYSTICK_Y_CENTER;
    float back = joystick.getX() - JOYSTICK_X_CENTER;
    side /= side > 0 ? JOYSTICK_MAX - JOYSTICK_Y_CENTER : JOYSTICK_Y_CENTER;
    back /= back > 0 ? JOYSTICK_MAX - JOYSTICK_X_CENTER : JOYSTICK_X_CENTER;

    const bool moved = fabsf(side) > 0.3f || fabsf(back) > 0.3f;
    if (moved) lyingDown = false;
    graphics.drawEyes(side, back, lyingDown, moved || joystick.isPressed());
}

uint8_t DisplayManager::getCommand() {
    return static_cast<uint8_t>(nextMove());
}

MOVE DisplayManager::nextMove() {
        if (pendingCommand != MOVE::NO_COMMAND) {
        const MOVE move = pendingCommand;
        pendingCommand = MOVE::NO_COMMAND;
        direction = MOVE::NONE;
        return move;
    }

    const int x = joystick.getX() - JOYSTICK_X_CENTER;
    const int y = joystick.getY() - JOYSTICK_Y_CENTER;
    const bool centered = abs(x) < JOYSTICK_DEAD_ZONE && abs(y) < JOYSTICK_DEAD_ZONE;

    if (centered || currentScreen != SCREEN::FACE) {
        if (direction == MOVE::NONE) return MOVE::NO_COMMAND;
        direction = MOVE::NONE;
        return MOVE::NONE;
    }

    if (direction == MOVE::NONE) {
        if (abs(x) >= abs(y)) direction = x > 0 ? MOVE::WALKING_F : MOVE::WALKING_B;
        else direction = y > 0 ? MOVE::ROTATION_CW : MOVE::ROTATION_ACW;
    }

    const bool fast = joystick.getX() == 0 || joystick.getX() == JOYSTICK_MAX;
    if (fast && direction == MOVE::WALKING_F) return MOVE::WALKING_F_FAST;
    if (fast && direction == MOVE::WALKING_B) return MOVE::WALKING_B_FAST;
    return direction;
}
