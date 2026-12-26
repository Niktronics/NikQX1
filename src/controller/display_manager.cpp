#include "display_manager.h"
#include <Arduino.h>
#include "images/purring_face_bitmap.h"
#include "images/tired_face_bitmap.h"
#include "images/starred_face_bitmap.h"
#include "images/strong_muscles_bitmap.h"

constexpr int SCREEN_WIDTH = 240;
constexpr int SCREEN_HEIGHT = 135;
constexpr uint32_t PERFORMANCE_CHANGE_INTERVAL = 200;
constexpr uint32_t STARTING_SCREEN_TIME = 1800;
constexpr uint32_t FACE_TIME = 4000;
constexpr uint32_t BORED_TIME = 30000;
constexpr uint16_t ZZZ_COLOR = 0x7C1C;

constexpr int JOYSTICK_X_CENTER = 1767;
constexpr int JOYSTICK_Y_CENTER = 1788;
constexpr int JOYSTICK_DEAD_ZONE = 600;
constexpr int MIN_COORDS = JOYSTICK_Y_CENTER - 900;
constexpr int MAX_COORDS = JOYSTICK_Y_CENTER + 900;

constexpr struct {
    const char* name;
    MOVE command;
}

PERFORMANCES[] = {
    {"Standing", MOVE::STANDING},
    {"Lie Down", MOVE::LIE_DOWN},
    {"Wave", MOVE::WAVE},
    {"Octopus", MOVE::OCTOPUS},
    {"Purring", MOVE::PURRING},
    {"Swimming", MOVE::SWIMMING},
    {"Pushups", MOVE::PUSHUPS}
};

constexpr unsigned int PERFORMANCES_COUNT = sizeof(PERFORMANCES) / sizeof(PERFORMANCES[0]);
int selectedPerformance = 0;

uint32_t lastPerformanceChange = 0;
uint32_t lastFaceDraw = -FACE_TIME;
bool lyingDown = false;

void DisplayManager::init() {
    tft.init();
    tft.setRotation(3);
    tft.fillScreen(TFT_BLACK);
    sprite.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT);
    currentScreen = SCREEN::STARTING;
}

void DisplayManager::loop() {
    int y = joystick.getY();
    uint32_t currentMillis = millis();
    bool pressed = joystick.isPressed();

    if (currentScreen == SCREEN::STARTING) drawStartingSprite();

    if (currentScreen == SCREEN::FACE && joystick.isLongPressed() && !menuOpenedByLongPress) {
        drawPerfSelSprite();
        menuOpenedByLongPress = true;
    }

    if (currentScreen == SCREEN::PERFORMANCE_SELECTION && currentMillis - lastPerformanceChange >= PERFORMANCE_CHANGE_INTERVAL) {

        if (y < MIN_COORDS && selectedPerformance > 0) {
            selectedPerformance--;
            lastPerformanceChange = currentMillis;
            drawPerfSelSprite();
        } else if (y > MAX_COORDS && selectedPerformance < PERFORMANCES_COUNT - 1) {
            selectedPerformance++;
            lastPerformanceChange = currentMillis;
            drawPerfSelSprite();
        }
    }

    if (currentScreen == SCREEN::PERFORMANCE_SELECTION && pressed && !previousPressed && !menuOpenedByLongPress) {
        pendingCommand = PERFORMANCES[selectedPerformance].command;
        lyingDown = pendingCommand == MOVE::LIE_DOWN;

    	switch (pendingCommand) {
			case MOVE::PUSHUPS: drawFaceSprite(FACE::STRONG_MUSCLES); break;
			case MOVE::WAVE: drawFaceSprite(FACE::STARRED); break;
			case MOVE::PURRING: drawFaceSprite(FACE::PURRING); break;
			default: currentScreen = SCREEN::FACE; lastFaceDraw = -FACE_TIME; break;
		}

    }

    if (!pressed) menuOpenedByLongPress = false;

    previousPressed = pressed;

    if (currentScreen == SCREEN::FACE && millis() - lastFaceDraw > FACE_TIME) drawEyes();

}

uint8_t DisplayManager::getCommand() {
    static MOVE direction = MOVE::NONE;
    if (pendingCommand != MOVE::NO_COMMAND) {
        const MOVE move = pendingCommand;
        pendingCommand = MOVE::NO_COMMAND;
        direction = MOVE::NONE;
        return static_cast<uint8_t>(move);
    }

    const int x = joystick.getX() - JOYSTICK_X_CENTER;
    const int y = joystick.getY() - JOYSTICK_Y_CENTER;
    const bool centered = abs(x) < JOYSTICK_DEAD_ZONE && abs(y) < JOYSTICK_DEAD_ZONE;

    if (centered || currentScreen != SCREEN::FACE) {
        if (direction == MOVE::NONE) return static_cast<uint8_t>(MOVE::NO_COMMAND);
        direction = MOVE::NONE;
        return static_cast<uint8_t>(MOVE::NONE);
    }

    if (direction == MOVE::NONE) {
        if (abs(x) >= abs(y)) direction = x > 0 ? MOVE::WALKING_F : MOVE::WALKING_B;
        else direction = y > 0 ? MOVE::ROTATION_CW : MOVE::ROTATION_ACW;
    }

    const bool fast = joystick.getX() == 0 || joystick.getX() == 4095;
    if (fast && direction == MOVE::WALKING_F) return static_cast<uint8_t>(MOVE::WALKING_F_FAST);
    if (fast && direction == MOVE::WALKING_B) return static_cast<uint8_t>(MOVE::WALKING_B_FAST);
    return static_cast<uint8_t>(direction);
}

void DisplayManager::drawStartingSprite() {
    static const uint32_t start = millis();
    const float progress = float(millis() - start) / STARTING_SCREEN_TIME;
    if (progress >= 1) {
        currentScreen = SCREEN::FACE;
        return;
    }

    const int slide = 200 * pow(1 - min(progress * 2, 1.0f), 3);
    const uint8_t opacity = 255 * min(progress * 4.5f, 1.0f);
    const uint16_t logoColor = sprite.alphaBlend(opacity, TFT_RED, TFT_BLACK);

    sprite.fillSprite(TFT_BLACK);
    sprite.fillSmoothRoundRect(18, 29, 48, 48, 12, logoColor, TFT_BLACK);
    sprite.fillRect(24, 122, 192 * progress, 3, TFT_RED);

    sprite.setTextDatum(TL_DATUM);
    sprite.setFreeFont(&FreeSansBold18pt7b);
    sprite.setTextColor(sprite.alphaBlend(opacity, TFT_WHITE, TFT_BLACK));
    sprite.drawString("N", 29, 40);
    sprite.setTextColor(TFT_WHITE);
    sprite.drawString("NikQX1", 82 + slide, 29);

    sprite.setFreeFont(&FreeSans9pt7b);
    sprite.drawString("Nicolo' D'Agostino", 47, 93 + slide);
    sprite.setTextColor(TFT_RED);
    sprite.drawString("CONTROLLER", 84 + slide, 63);
    sprite.pushSprite(0, 0);
}


void DisplayManager::drawPerfSelSprite() {

    currentScreen = SCREEN::PERFORMANCE_SELECTION;
    sprite.fillSprite(TFT_BLACK);

    sprite.setFreeFont(&FreeSansBold9pt7b);
    sprite.setTextDatum(TL_DATUM);
    sprite.setTextColor(TFT_WHITE);
    sprite.drawString("ANIMAZIONI", 14, 8);
    sprite.setFreeFont(&FreeSans9pt7b);
    sprite.drawFastHLine(14, 31, SCREEN_WIDTH - 28, TFT_DARKGREEN);

    sprite.setFreeFont(&FreeSansBold12pt7b);
    sprite.setTextColor(TFT_WHITE);
    sprite.setTextDatum(MC_DATUM);
    sprite.drawString(PERFORMANCES[selectedPerformance].name, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);

    uint16_t previousColor = selectedPerformance > 0 ? TFT_GREEN : TFT_DARKGREY;
    uint16_t nextColor = selectedPerformance < PERFORMANCES_COUNT - 1 ? TFT_GREEN : TFT_DARKGREY;

    sprite.drawRoundRect(8, 56, 11, 23, 4, previousColor);
    sprite.fillTriangle(11, 67, 16, 62, 16, 72, previousColor);
    sprite.drawRoundRect(221, 56, 11, 23, 4, nextColor);
    sprite.fillTriangle(229, 67, 224, 62, 224, 72, nextColor);

    sprite.setFreeFont(&FreeSansBold12pt7b);
    sprite.setTextColor(TFT_WHITE);
    sprite.setTextDatum(MC_DATUM);

    constexpr int progressX = 70;
    constexpr int progressY = 116;
    constexpr int segmentWidth = 13;
    constexpr int segmentGap = 4;
    for (unsigned int i = 0; i < PERFORMANCES_COUNT; i++) {
        const uint16_t segmentColor = i == selectedPerformance ? TFT_GREEN : TFT_DARKGREY;
        sprite.fillRoundRect(progressX + i * (segmentWidth + segmentGap), progressY, segmentWidth, 4, 2, segmentColor);
    }

    sprite.pushSprite(0, 0);
}

void DisplayManager::drawFaceSprite(FACE face) {
	currentScreen = SCREEN::FACE;
	lastFaceDraw = millis();
	sprite.fillSprite(TFT_BLACK);

	const unsigned char* bitmap = nullptr;
	switch (face) {
		case FACE::PURRING: bitmap = BITMAP_PURRING_FACE; break;
		case FACE::TIRED: bitmap = BITMAP_TIRED_FACE; break;
		case FACE::STARRED: bitmap = BITMAP_STARRED_FACE; break;
		case FACE::STRONG_MUSCLES: bitmap = BITMAP_STRONG_MUSCLES; break;
	}

	sprite.drawBitmap(0, 0, bitmap, SCREEN_WIDTH, SCREEN_HEIGHT, TFT_WHITE);
	sprite.pushSprite(0, 0);

}

void DisplayManager::drawEyes() {
    static uint32_t lastFrame = 0, nextBlink = 0, lastActive = 0;
    static float lookX = 0, lookY = 0, sleep = 0;

    const uint32_t time = millis();
    if (time - lastFrame < 20) return;
    if (time - lastFrame > 500) lastActive = time;
    lastFrame = time;

    float side = joystick.getY() - JOYSTICK_Y_CENTER;
    float back = joystick.getX() - JOYSTICK_X_CENTER;
    side /= side > 0 ? 4095 - JOYSTICK_Y_CENTER : JOYSTICK_Y_CENTER;
    back /= back > 0 ? 4095 - JOYSTICK_X_CENTER : JOYSTICK_X_CENTER;
    const bool moved = fabsf(side) > 0.3f || fabsf(back) > 0.3f;
    if (moved) lyingDown = false;
    if (moved || joystick.isPressed()) lastActive = time;
    if (lyingDown || time - lastActive > BORED_TIME) sleep += (1 - sleep) * 0.02f;
    else sleep -= sleep * 0.2f;

    if (fabsf(back) > fabsf(side)) side = 0;
    else back = 0;

    lookX += (side * 26 - lookX) * 0.2f;
    lookY += (back * (back > 0 ? 27 : 8) - lookY) * 0.2f;
    const float sway = sinf(time / 1000.0f);

    if (time > nextBlink + 130) nextBlink = time + random(2000, 6000);

    sprite.fillSprite(TFT_BLACK);
    for (int eye : {-1, 1}) {
        const float height = time > nextBlink ? 6 : (72 + eye * (lookX * 0.2f + sway * 3)) * (1 - 0.85f * sleep);
        drawEye(120 + eye * 45 + lookX + sway * 6, 67 + lookY + sleep * 20, height);
    }
    if (sleep > 0.9f) drawZzz(time);
    sprite.pushSprite(0, 0);
}

void DisplayManager::drawEye(float centerX, float centerY, float height) {
    const float radius = min(18.0f, height / 2);

    for (int y = centerY - height / 2 - 1; y <= centerY + height / 2 + 1; y++) {
        for (int x = centerX - 29; x <= centerX + 29; x++) {
            const float dx = max(fabsf(x - centerX) - (28 - radius), 0.0f);
            const float dy = max(fabsf(y - centerY) - (height / 2 - radius), 0.0f);
            const float cover = radius + 0.5f - sqrtf(dx * dx + dy * dy);
            if (cover >= 1) sprite.drawPixel(x, y, TFT_WHITE);
            else if (cover > 0) sprite.drawPixel(x, y, sprite.alphaBlend(255 * powf(cover, 0.45f), TFT_WHITE, TFT_BLACK));
        }
    }
}

void DisplayManager::drawZzz(uint32_t time) {
    sprite.setTextDatum(MC_DATUM);
    for (int i = 0; i < 5; i++) {
        const float rise = fmodf(time / 4000.0f + i / 5.0f, 1.0f);
        sprite.setFreeFont(rise < 0.45f ? &FreeSansBold9pt7b : rise < 0.8f ? &FreeSansBold12pt7b : &FreeSansBold18pt7b);
        sprite.setTextColor(sprite.alphaBlend(255 * sinf(PI * rise), ZZZ_COLOR, TFT_BLACK));
        sprite.drawString("z", 130 + 95 * rise + 2 * sinf(rise * 10), 68 - 58 * rise);
    }
}
