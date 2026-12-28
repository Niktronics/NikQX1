#include <Arduino.h>
#include <shared/esp_now_manager.h>
#include <servo_manager.h>
#include <motion_manager.h>
#include <shared/logger.h>

EspNowManager espNowManager;
RobotStatus robotStatus;
int serialAnimation = -1;
ServoManager servoManager;
MotionManager motionManager(servoManager);

using LEG = MotionManager::LEG;
using MOVE = MotionManager::MOVE;
using FRAME = MotionManager::FRAME;

void handleSerialCommand();
void handleReceivedMove();

void setup() {
    Serial.begin(115200);
    servoManager.init();
    if (!espNowManager.init()) LOG("Errore inizializzazione ESP-NOW");

    pinMode(26, OUTPUT);
    digitalWrite(26, HIGH);

    // motionManager.perform(MOVE::PUSHUPS);
    // delay(1500);
    // servoManager.setAllTorque(false);


}

void loop() {
    // motionManager.debugPower(LEG::RR, true);
    // motionManager.debugPower(true);
    // motionManager.debugFK(LEG::FL, false);
    // motionManager.debugFK(false);

    handleSerialCommand();
    handleReceivedMove();

    motionManager.loop();
    if (serialAnimation >= 0 && motionManager.currentMove == MOVE::NONE) {
        Serial.printf("Comando eseguito: %d \n", serialAnimation);
        serialAnimation = -1;
    }

    delay(10);
}

// 0=STOP 1=STANDING 2=LIE_DOWN 3=WAVE 4=OCTOPUS 5=PURRING 6=SWIMMING 7=PUSHUPS
// 8=WALKING_F 9=WALKING_B 10=ROTATION_CW 11=ROTATION_ACW 13=WALKING_F_FAST 14=WALKING_B_FAST 99=FORCE_STOP
void handleSerialCommand() {
    static char buffer[16];
    static uint8_t index = 0;

    while (Serial.available() > 0) {
        char c = (char) Serial.read();

        if (c == '\n' || c == '\r') {
            buffer[index] = '\0';

            if (index > 0) {
                int cmd = atoi(buffer); // ascii to integer

                if (isValidCommand(cmd)) {
                    if (serialAnimation >= 0) Serial.printf("Comando interrotto: %d\n", serialAnimation);
                    serialAnimation = -1;
                    motionManager.perform(static_cast<MOVE>(cmd));
                    const bool animation = cmd <= 7 || cmd == static_cast<int>(MOVE::HAPPY_DANCE) || cmd == static_cast<int>(MOVE::CURIOUS_TILT);
                    if (animation && motionManager.currentMove != MOVE::NONE) {
                        serialAnimation = cmd;
                    } else {
                        Serial.printf("Comando eseguito: %d \n", cmd);
                    }
                } else {
                    LOGF("Comando non valido: %s (usare 0-11, 13-16 o 99) \n", buffer);
                }
            }

            index = 0;
        } else if (index < sizeof(buffer) - 1 && isDigit(c)) {
            buffer[index++] = c;
        }
    }
}

void handleReceivedMove() {
    const MOVE move = espNowManager.readCommand();
    if (move == MOVE::NO_COMMAND) return;

    if (serialAnimation >= 0) Serial.printf("Comando interrotto: %d\n", serialAnimation);
    serialAnimation = -1;
    robotStatus.lastCommand = move;
    espNowManager.sendStatus(robotStatus);
    LOGF("Comando espnow ricevuto: %u\n", static_cast<unsigned>(move));
    motionManager.perform(move);
}
