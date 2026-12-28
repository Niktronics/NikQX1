#include <Arduino.h>
#include <esp_sleep.h>
#include "joystick.h"
#include "display_manager.h"
#include <shared/esp_now_manager.h>
#include <shared/logger.h>

constexpr gpio_num_t JOYSTICK_BUTTON_GPIO = GPIO_NUM_32;
constexpr uint32_t INACTIVITY_TIMEOUT = 120000;
constexpr int JOYSTICK_ACTIVITY_THRESHOLD = 90;
constexpr uint32_t DEBUG_INTERVAL = 200;

Joystick joystick;
DisplayManager displayManager(joystick);
EspNowManager espNowManager;
RobotStatus robotStatus;

void enterDeepSleep();
bool hasJoystickActivity(int x, int y, int previousX, int previousY, bool pressed, bool previousPressed);

void setup() {
    Serial.begin(115200);
    joystick.init();
    displayManager.init();
    if (!espNowManager.init()) LOG("Errore inizializzazione ESP-NOW");
}

void loop() {
    static bool initialized = false;
    static int previousX = 0;
    static int previousY = 0;
    static bool previousPressed = false;
    static uint32_t lastActivityTime = millis();
    static uint32_t lastDebugTime = 0;

    joystick.loop();

    const int x = joystick.getX();
    const int y = joystick.getY();
    const bool pressed = joystick.isPressed();

    if (!initialized || hasJoystickActivity(x, y, previousX, previousY, pressed, previousPressed)) {
        lastActivityTime = millis();
        initialized = true;
        previousX = x;
        previousY = y;
        previousPressed = pressed;
    }

    if (millis() - lastActivityTime >= INACTIVITY_TIMEOUT) enterDeepSleep();

    displayManager.loop();
    uint8_t command = displayManager.getCommand();
    if (command != static_cast<uint8_t>(MOVE::NO_COMMAND)) lastActivityTime = millis();
    espNowManager.sendCommand(command);

    if (espNowManager.readStatus(robotStatus)) {
        LOGF("[ESP-NOW] Comando ricevuto dal robot: %u\n", static_cast<unsigned>(robotStatus.lastCommand));
    }

    if (millis() - lastDebugTime >= DEBUG_INTERVAL) {
        lastDebugTime = millis();
        LOGF("x: %d y: %d pressed: %d longPressed: %d doubleClicked: %d\n",
                      x, y, pressed, joystick.isLongPressed(), joystick.isDoubleClicked());
    }

    delay(5);
}

void enterDeepSleep() {
    esp_sleep_enable_ext0_wakeup(JOYSTICK_BUTTON_GPIO, 0);
    while (digitalRead(JOYSTICK_BUTTON_GPIO) == LOW) delay(10);
    delay(50);
    esp_deep_sleep_start();
}

bool hasJoystickActivity(int x, int y, int previousX, int previousY, bool pressed, bool previousPressed) {
    return abs(x - previousX) >= JOYSTICK_ACTIVITY_THRESHOLD || abs(y - previousY) >= JOYSTICK_ACTIVITY_THRESHOLD || pressed != previousPressed;
}
