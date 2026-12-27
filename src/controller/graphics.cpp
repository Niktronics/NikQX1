#include "graphics.h"
#include <Arduino.h>

constexpr int SCREEN_WIDTH = 240;
constexpr int SCREEN_HEIGHT = 135;
constexpr uint32_t STARTING_SCREEN_TIME = 1800;
constexpr uint32_t BORED_TIME = 30000;
constexpr uint16_t ZZZ_COLOR = 0x7C1C;

void Graphics::init() {
    tft.init();
    tft.setRotation(3);
    tft.fillScreen(TFT_BLACK);
    sprite.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT);
}

bool Graphics::drawStarting() {
    static const uint32_t start = millis();
    const float progress = float(millis() - start) / STARTING_SCREEN_TIME;
    if (progress >= 1) return false;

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
    sprite.drawString("NikQX2", 82 + slide, 29);

    sprite.setFreeFont(&FreeSans9pt7b);
    sprite.drawString("Nicolo' D'Agostino", 47, 93 + slide);
    sprite.setTextColor(TFT_RED);
    sprite.drawString("CONTROLLER", 84 + slide, 63);
    sprite.pushSprite(0, 0);
    return true;
}

void Graphics::drawMenu(const char* name, int selected, int count) {
    const uint16_t previousColor = selected > 0 ? TFT_GREEN : TFT_DARKGREY;
    const uint16_t nextColor = selected < count - 1 ? TFT_GREEN : TFT_DARKGREY;

    sprite.fillSprite(TFT_BLACK);
    sprite.setTextColor(TFT_WHITE);

    sprite.setTextDatum(TL_DATUM);
    sprite.setFreeFont(&FreeSansBold9pt7b);
    sprite.drawString("ANIMAZIONI", 14, 8);
    sprite.drawFastHLine(14, 31, SCREEN_WIDTH - 28, TFT_DARKGREEN);

    sprite.setTextDatum(MC_DATUM);
    sprite.setFreeFont(&FreeSansBold12pt7b);
    sprite.drawString(name, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);

    sprite.drawRoundRect(8, 56, 11, 23, 4, previousColor);
    sprite.fillTriangle(11, 67, 16, 62, 16, 72, previousColor);
    sprite.drawRoundRect(221, 56, 11, 23, 4, nextColor);
    sprite.fillTriangle(229, 67, 224, 62, 224, 72, nextColor);

    for (int i = 0; i < count; i++) {
        sprite.fillRoundRect(70 + i * 17, 116, 13, 4, 2, i == selected ? TFT_GREEN : TFT_DARKGREY);
    }
    sprite.pushSprite(0, 0);
}

void Graphics::drawBitmap(const unsigned char* bitmap) {
    sprite.fillSprite(TFT_BLACK);
    sprite.drawBitmap(0, 0, bitmap, SCREEN_WIDTH, SCREEN_HEIGHT, TFT_WHITE);
    sprite.pushSprite(0, 0);
}

void Graphics::drawEyes(float side, float back, bool lyingDown, bool active) {
    static uint32_t lastFrame = 0, nextBlink = 0, lastActive = 0;
    static float lookX = 0, lookY = 0, sleep = 0;

    const uint32_t time = millis();
    if (time - lastFrame < 20) return;
    if (time - lastFrame > 500) lastActive = time;
    lastFrame = time;
    if (active) lastActive = time;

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

void Graphics::drawEye(float centerX, float centerY, float height) {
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

void Graphics::drawZzz(uint32_t time) {
    sprite.setTextDatum(MC_DATUM);
    for (int i = 0; i < 5; i++) {
        const float rise = fmodf(time / 4000.0f + i / 5.0f, 1.0f);
        sprite.setFreeFont(rise < 0.45f ? &FreeSansBold9pt7b : rise < 0.8f ? &FreeSansBold12pt7b : &FreeSansBold18pt7b);
        sprite.setTextColor(sprite.alphaBlend(255 * sinf(PI * rise), ZZZ_COLOR, TFT_BLACK));
        sprite.drawString("z", 130 + 95 * rise + 2 * sinf(rise * 10), 68 - 58 * rise);
    }
}
