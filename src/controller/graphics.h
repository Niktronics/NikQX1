#pragma once

#include <TFT_eSPI.h>

class Graphics {
    public:
        void init();
        bool drawStarting();
        void drawMenu(const char* oldName, const char* name, int from, int selected,
                      int count, float progress);
        void drawBitmap(const unsigned char* bitmap);
        void drawEyes(float side, float back, bool lyingDown, bool active);

    private:
        TFT_eSPI tft;
        TFT_eSprite sprite = TFT_eSprite(&tft);

        void drawMenuLabel(const char* text, int x, float opacity);
        void drawEye(float centerX, float centerY, float height);
        void drawZzz(uint32_t time);
};
