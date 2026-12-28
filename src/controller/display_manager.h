#pragma once

#include "graphics.h"
#include "joystick.h"
#include <shared/commands.h>

class DisplayManager {
    public:
        DisplayManager(Joystick& js) : joystick(js) {}
        void init();
        void loop();
        uint8_t getCommand();

    private:
        enum class SCREEN {
            STARTING, FACE, MENU
        };

        Joystick& joystick;
        Graphics graphics;

        SCREEN currentScreen = SCREEN::STARTING;
        MOVE pendingCommand = MOVE::NO_COMMAND;
        MOVE direction = MOVE::NONE;
        int selected = 0;
        int previousSelection = 0;
        bool previousPressed = false;
        bool lyingDown = false;
        bool waitForCenter = false;
        uint32_t lastMenuChange = 0;
        uint32_t lastMenuFrame = 0;
        uint32_t bitmapEnd = 0;

        void openMenu();
        void updateMenu();
        void confirmMenu();
        void drawMenu(float progress);
        void updateFace();
        MOVE nextMove();
};
