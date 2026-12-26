#include "motion_manager.h"

void MotionManager::performStanding(int speed, int acc) {
    if (!speed) speed = 1800; // !speed -> speed == 0
    if (!acc) acc = 144;      // !acc -> acc == 0

    moveAllLegs(standing, speed, acc, true);
    delay(10);
    while (isMoving(LEG::FR)) { delay(10); }
}

void MotionManager::performLieDown(int speed, int acc) {
    if (!speed) speed = 1800;
    if (!acc) acc = 144;

    moveAllLegs(standing, speed, acc, true);
    delay(10);
    while (isMoving(LEG::FR)) { delay(10); }

    constexpr Point down = {-10.48f, 8.02f, 7.57f};
    moveAllLegs(down, speed, acc, true);
    delay(10);
    while (isMoving(LEG::FR)) { delay(10); }
}

void MotionManager::performWave(int speed, int acc) {
    if (!speed) speed = 1800;
    if (!acc) acc = 144;

    constexpr Point support = {-4.23f, 4.74f, -0.57f};
    constexpr Point left = {1.5f, 4.9f, 15.35f};
    constexpr Point right = {-4.5f, 2.58f, 15.35f};
    moveLegs(standing, support, standing, standing, speed, acc, true);

    for (int i = 0; i < 4; i++) {
        moveLeg(LEG::FR, left, speed, acc);
        delay(10);
        while (isMoving(LEG::FR)) { delay(10); }
        moveLeg(LEG::FR, right, speed, acc);
        delay(10);
        while (isMoving(LEG::FR)) { delay(10); }
    }

    moveLeg(LEG::FR, standing, 3400, 0, true);
    delay(10);
    while (isMoving(LEG::FR)) { delay(10); }
    moveLeg(LEG::FL, standing, 3400, 0, true);
    delay(10);
    while (isMoving(LEG::FL)) { delay(10); }
}

void MotionManager::performOctopus(int speed, int acc) {
    if (!speed) speed = 1300;
    if (!acc) acc = 144;

    constexpr Point up = {-13.20f, -0.14f, 7.09f};
    constexpr Point down = {-5.34f, -0.09f, -0.65f};
    for (int i = 0; i < 4; i++) {
        moveAllLegs(up, speed, acc, true);
        delay(10);
        while (isMoving()) { delay(10); }
        moveAllLegs(down, speed, acc, true);
        delay(10);
        while (isMoving()) { delay(10); }
    }
    moveAllLegs(standing, speed, acc, true);
    delay(10);
    while (isMoving(LEG::FR)) { delay(10); }
}

void MotionManager::performPurring(int speed, int acc) {
    if (!speed) speed = 1300;
    if (!acc) acc = 200;

    constexpr Point front = {2.86f, 9.68f, 13.68f};
    constexpr Point first = {3.01f, 10.31f, 13.12f};
    constexpr Point second = {2.17f, 7.42f, 14.94f};
    moveLegs(front, front, standing, standing, speed, acc, true);
    delay(10);
    while (isMoving()) { delay(10); }

    speed = 700;
    moveLeg(LEG::FL, second, speed, acc, true);
    for (int i = 0; i < 7; i++) {
        delay(10);
        while (isMoving()) { delay(10); }
        moveLegs(second, first, SKIP, SKIP, speed, acc, true);
        delay(10);
        while (isMoving()) { delay(10); }
        moveLegs(first, second, SKIP, SKIP, speed, acc, true);
    }
    moveAllLegs(standing, speed, acc, true);
    delay(10);
    while (isMoving(LEG::FR)) { delay(10); }
}

void MotionManager::performSwimming(int speed, int acc) {
    if (!speed) speed = 1300;
    if (!acc) acc = 144;

    constexpr Point front1 = {-8.73f, -9.9f, 7.23f};
    constexpr Point front2 = {-12.41f, -4.5f, 7.23f};
    constexpr Point rear1 = {-8.73f, 9.9f, 7.23f};
    constexpr Point rear2 = {-12.41f, 4.5f, 7.23f};

    for (int i = 0; i < 5; i++) {
        moveLegs(front1, front1, rear1, rear1, speed, acc, true);
        delay(10);
        while (isMoving()) { delay(10); }
        moveLegs(front2, front2, rear2, rear2, speed, acc, true);
        delay(10);
        while (isMoving()) { delay(10); }
    }
    moveAllLegs(standing, speed, acc, true);
    delay(10);
    while (isMoving(LEG::FR)) { delay(10); }
}

void MotionManager::performPushups(int speed, int acc) {
    if (!speed) speed = 800;
    if (!acc) acc = 100;

    constexpr Point rear = {0.0f, 5.0f, 0.0f};
    constexpr Point up = {-5.0f, 0.0f, 0.0f};
    constexpr Point down = {-11.3f, 0.0f, 2.19f};

    moveLegs(up, up, rear, rear, speed, acc, true);
    delay(10);
    while (isMoving()) { delay(10); }

    for (int i = 0; i < 8; i++) {
        moveLegs(down, down, SKIP, SKIP, speed, acc, true);
        delay(10);
        while (isMoving()) { delay(10); }
        moveLegs(up, up, SKIP, SKIP, speed, acc, true);
        delay(10);
        while (isMoving()) { delay(10); }
    }
    moveAllLegs(standing, speed, acc, true);
    delay(10);
    while (isMoving()) { delay(10); }
}
