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

void Graphics::drawMenu(const char* oldName, const char* name, int from, int selected,
                        int count, float progress) {
    const int center = SCREEN_WIDTH / 2;
    int direction = selected - from;
    if (direction > 1) direction = -1;
    else if (direction < -1) direction = 1;
    const int travel = 160;
    const int offset = lroundf(travel * progress);
    const uint16_t grey = 0x39E8;

    sprite.fillSprite(TFT_BLACK);
    sprite.setTextDatum(TL_DATUM);
    sprite.setFreeFont(&FreeSansBold9pt7b);
    sprite.setTextColor(TFT_WHITE);
    sprite.drawString("ANIMATIONS", 14, 9);
    sprite.drawFastHLine(14, 32, SCREEN_WIDTH - 28, grey);

    char counter[16];
    snprintf(counter, sizeof(counter), "%02d / %02d", selected + 1, count);
    sprite.setTextColor(0xCE79);
    sprite.drawString(counter, 171, 9);

    sprite.setTextDatum(MC_DATUM);
    sprite.setFreeFont(&FreeSansBold12pt7b);
    drawMenuLabel(oldName, center - direction * offset, 1 - progress);
    drawMenuLabel(name, center + direction * (travel - offset), progress);

    sprite.fillRect(0, 45, 34, 50, TFT_BLACK);
    sprite.fillRect(SCREEN_WIDTH - 34, 45, 34, 50, TFT_BLACK);
    sprite.drawWideLine(20, 63, 13, 71, 3, TFT_WHITE, TFT_BLACK);
    sprite.drawWideLine(13, 71, 20, 79, 3, TFT_WHITE, TFT_BLACK);
    sprite.drawWideLine(219, 63, 226, 71, 3, TFT_WHITE, TFT_BLACK);
    sprite.drawWideLine(226, 71, 219, 79, 3, TFT_WHITE, TFT_BLACK);

    const int gap = 18;
    const int first = center - (count - 1) * gap / 2;
    for (int i = 0; i < count; i++) {
        sprite.fillRoundRect(first + i * gap - 5, 113, 10, 4, 2, 0x630C);
    }
    int marker = first + from * gap + lroundf(direction * gap * progress);
    if (marker > first + (count - 1) * gap + gap / 2) marker -= count * gap;
    else if (marker < first - gap / 2) marker += count * gap;
    sprite.fillRoundRect(marker - 8, 112, 16, 6, 3, TFT_RED);
    sprite.pushSprite(0, 0);
}

void Graphics::drawMenuLabel(const char* text, int x, float opacity) {
    if (opacity <= 0) return;
    const int alpha = lroundf(255 * opacity);
    sprite.setTextColor(alpha == 255 ? TFT_WHITE : sprite.alphaBlend(alpha, TFT_WHITE, TFT_BLACK));
    sprite.drawString(text, x, 70);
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
