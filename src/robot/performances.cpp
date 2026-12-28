#include "motion_manager.h"

void MotionManager::performStanding(int speed, int acc) {
    if (!speed) speed = 1800; // !speed -> speed == 0
    if (!acc) acc = 144;      // !acc -> acc == 0

    if (animationStep == 0) moveAllLegs(standing, speed, acc, true);
    else currentMove = MOVE::NONE;
}

void MotionManager::performLieDown(int speed, int acc) {
    if (!speed) speed = 1800;
    if (!acc) acc = 144;

    constexpr Point down = {-10.48f, 8.02f, 7.57f};
    if (animationStep == 0) moveAllLegs(standing, speed, acc, true);
    else if (animationStep == 1) moveAllLegs(down, speed, acc, true);
    else currentMove = MOVE::NONE;
}

void MotionManager::performWave(int speed, int acc) {
    if (!speed) speed = 1800;
    if (!acc) acc = 144;

    constexpr Point support = {-4.23f, 4.74f, -0.57f};
    constexpr Point left = {1.5f, 4.9f, 15.35f};
    constexpr Point right = {-4.5f, 2.58f, 15.35f};

    if (animationStep == 0) moveLegs(standing, support, standing, standing, speed, acc, true);
    else if (animationStep <= 8) moveLeg(LEG::FR, animationStep % 2 ? left : right, speed, acc);
    else if (animationStep == 9) moveLeg(LEG::FR, standing, 3400, 0, true);
    else if (animationStep == 10) moveLeg(LEG::FL, standing, 3400, 0, true);
    else currentMove = MOVE::NONE;
}

void MotionManager::performOctopus(int speed, int acc) {
    if (!speed) speed = 1300;
    if (!acc) acc = 144;

    constexpr Point up = {-13.20f, -0.14f, 7.09f};
    constexpr Point down = {-5.34f, -0.09f, -0.65f};
    if (animationStep < 8) moveAllLegs(animationStep % 2 ? down : up, speed, acc, true);
    else if (animationStep == 8) moveAllLegs(standing, speed, acc, true);
    else currentMove = MOVE::NONE;
}

void MotionManager::performPurring(int speed, int acc) {
    if (!speed) speed = 1300;
    if (!acc) acc = 200;

    constexpr Point front = {2.86f, 9.68f, 13.68f};
    constexpr Point first = {3.01f, 10.31f, 13.12f};
    constexpr Point second = {2.17f, 7.42f, 14.94f};

    if (animationStep == 0) moveLegs(front, front, standing, standing, speed, acc, true);
    else if (animationStep == 1) moveLeg(LEG::FL, second, 700, acc, true);
    else if (animationStep <= 15) {
        const Point a = animationStep % 2 ? first : second;
        const Point b = animationStep % 2 ? second : first;
        moveLegs(a, b, SKIP, SKIP, 700, acc, true);
    } else if (animationStep == 16) moveAllLegs(standing, 700, acc, true);
    else currentMove = MOVE::NONE;
}

void MotionManager::performSwimming(int speed, int acc) {
    if (!speed) speed = 1300;
    if (!acc) acc = 144;

    constexpr Point front1 = {-8.73f, -9.9f, 7.23f};
    constexpr Point front2 = {-12.41f, -4.5f, 7.23f};
    constexpr Point rear1 = {-8.73f, 9.9f, 7.23f};
    constexpr Point rear2 = {-12.41f, 4.5f, 7.23f};

    if (animationStep < 10) {
        const Point front = animationStep % 2 ? front2 : front1;
        const Point rear = animationStep % 2 ? rear2 : rear1;
        moveLegs(front, front, rear, rear, speed, acc, true);
    } else if (animationStep == 10) moveAllLegs(standing, speed, acc, true);
    else currentMove = MOVE::NONE;
}

void MotionManager::performPushups(int speed, int acc) {
    if (!speed) speed = 800;
    if (!acc) acc = 100;

    constexpr Point rear = {0.0f, 5.0f, 0.0f};
    constexpr Point up = {-5.0f, 0.0f, 0.0f};
    constexpr Point down = {-11.3f, 0.0f, 2.19f};

    if (animationStep == 0) moveLegs(up, up, rear, rear, speed, acc, true);
    else if (animationStep <= 16) {
        const Point front = animationStep % 2 ? down : up;
        moveLegs(front, front, SKIP, SKIP, speed, acc, true);
    } else if (animationStep == 17) moveAllLegs(standing, speed, acc, true);
    else currentMove = MOVE::NONE;
}

void MotionManager::performHappyDance() {
    constexpr Point lifted = {-7.29f, 5.61f, 0.42f};

    if (animationStep < 12) {
        const Point a = animationStep % 2 == 0 ? lifted : standing;
        const Point b = animationStep % 2 == 0 ? standing : lifted;
        moveLegs(a, b, b, a, 3600, 255, true);
    } else if (animationStep == 12) {
        moveAllLegs(standing, 3600, 255, true);
    } else {
        currentMove = MOVE::NONE;
    }
}

void MotionManager::performCuriousTilt() {
    constexpr Point tilted = {-8.32f, 6.40f, 1.36f};

    switch (animationStep) {
        case 0: moveLegs(tilted, standing, tilted, standing, 550, 65, true); break;
        case 1: moveAllLegs(standing, 550, 65, true); break;
        case 2: moveLegs(standing, tilted, standing, tilted, 550, 65, true); break;
        case 3: moveAllLegs(standing, 550, 65, true); break;
        default: currentMove = MOVE::NONE; break;
    }
}
