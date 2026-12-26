#pragma once

#include <C:\Users\user\Documents\PlatformIO\Projects\NikQX1\.pio\libdeps\controller\TFT_eSPI\TFT_eSPI.h>
#include "joystick.h"
#include <shared/commands.h>

class DisplayManager {
    public:
        DisplayManager(Joystick& js) : joystick(js) {};
        void init();
        void loop();
		uint8_t getCommand();
    private:
        Joystick& joystick;
        TFT_eSPI tft;
        TFT_eSprite sprite = TFT_eSprite(&tft);
        
        enum class SCREEN {
            NONE, STARTING, PERFORMANCE_SELECTION, FACE
        };

		enum class FACE {
			STARRED, PURRING, TIRED, STRONG_MUSCLES
		};

		SCREEN currentScreen = SCREEN::NONE;
		MOVE pendingCommand = MOVE::NO_COMMAND;
		bool menuOpenedByLongPress = false;
		bool previousPressed = false;

		void drawStartingSprite();
        void drawPerfSelSprite();
		void drawFaceSprite(FACE face);
		void drawEyes();
		void drawEye(float centerX, float centerY, float height);
		void drawZzz(uint32_t time);
};
