#pragma once

#include <C:\Users\user\Documents\PlatformIO\Projects\NikQX1\.pio\libdeps\controller\TFT_eSPI\TFT_eSPI.h>

class Graphics {
    public:
        void init();
        bool drawStarting();
        void drawMenu(const char* name, int selected, int count);
        void drawBitmap(const unsigned char* bitmap);
        void drawEyes(float side, float back, bool lyingDown, bool active);

    private:
        TFT_eSPI tft;
        TFT_eSprite sprite = TFT_eSprite(&tft);

        void drawEye(float centerX, float centerY, float height);
        void drawZzz(uint32_t time);
};
