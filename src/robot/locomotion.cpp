#include "motion_manager.h"

void MotionManager::performWalkingLoop() {
    if (currentMove != MOVE::WALKING_F && currentMove != MOVE::WALKING_B) return;

    constexpr int speed = 3400;
    constexpr int acc = 0;

    constexpr Point FSWING_1  = {-10.96f, 7.35f, 7.50f};
    constexpr Point FSTANCE_1 = {-3.49f, 7.08f, -0.18f};
    constexpr Point RSTANCE_1 = {-4.51f, 0.68f, -0.62f};

    constexpr Point FSWING_2  = {-8.42f, 5.67f, 1.06f};
    constexpr Point FSTANCE_2 = {-7.83f, 0.98f, -0.18f};
    constexpr Point RSTANCE_2 = {-2.89f, 3.53f, -0.62f};

    const Point right[] = {FSWING_1, FSWING_2, FSTANCE_1, FSTANCE_2};
    const Point left[]  = {FSTANCE_1, FSTANCE_2, FSWING_1, FSWING_2};
    const Point rear[]  = {RSTANCE_1, RSTANCE_2, RSTANCE_1, RSTANCE_2};

    for (int i = 0; i < 4; i++) {
        if (currentMove == MOVE::WALKING_F) moveLegs(right[i], left[i], rear[i], rear[i], speed, acc, true);
        else moveLegs(rear[i], rear[i], right[i], left[i], speed, acc, true);

        delay(5);
        while (isMoving()) { delay(2); }
    }
}

void MotionManager::performWalkingLoop2() {
    if (currentMove != MOVE::WALKING_F && currentMove != MOVE::WALKING_B) return;

    constexpr int speed = 3400;
    constexpr int acc = 0;
    const float phaseTime = fastWalking ? 90 : 140;

    constexpr Point front[] = {
        {-7.533f, 3.713f,  0.017f},
        {-6.307f, 6.605f,  0.383f},
        {-4.118f, 4.797f, -0.571f},
        {-5.793f, 2.601f, -0.567f}
    };

    constexpr Point rear[] = {
        {-5.696f, 2.744f, -0.571f},
        {-4.005f, 4.928f, -0.567f},
        {-5.528f, 6.323f,  0.017f},
        {-8.006f, 4.393f,  0.383f}
    };

    static uint32_t lastTime = 0;
    static float progress = 0;

    if (walkingDirection != currentMove) {
        walkingDirection = currentMove;
        moveAllLegs(standing, 1100, acc, true);
        lastAnimationStep = millis();
        animationMoving = true;
        progress = 0;
        return;
    }
    if (animationMoving) {
        if (!waitForMove()) return;
        animationMoving = false;
        lastTime = millis();
    }

    const bool forward = currentMove == MOVE::WALKING_F;
    const uint32_t time = millis();
    progress += (time - lastTime) / phaseTime;
    lastTime = time;
    const int phase = progress;
    const float t = progress - phase;
    const float blend = min(progress / 4, 1.0f);

    auto curve = [&](float a, float b, float c, float d, float rest) {
        const float pos = b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
        return rest + blend * (pos - rest);
    };

    Point legs[4] = {};
    for (int leg = 0; leg < 4; leg++) {
        const Point* path = (leg < 2) == forward ? front : rear;
        const int i = phase + leg % 2 * 2;
        const Point& a = path[(i + 3) % 4];
        const Point& b = path[i % 4];
        const Point& c = path[(i + 1) % 4];
        const Point& d = path[(i + 2) % 4];
        legs[leg] = {
            curve(a.x, b.x, c.x, d.x, standing.x),
            curve(a.y, b.y, c.y, d.y, standing.y),
            curve(a.z, b.z, c.z, d.z, standing.z)
        };
    }
    moveLegs(legs[0], legs[1], legs[2], legs[3], speed, acc, true);
}

void MotionManager::performRotationLoop() {
    if (currentMove != MOVE::ROTATION_CW && currentMove != MOVE::ROTATION_ACW) return;

    constexpr int speed = 3400;
    constexpr int acc = 0;

    constexpr Point STANCE = {5.0f, 0.01f, 0.0f};
    constexpr Point SWING = {-7.3f, 6.52f, 0.8f};
    const Point TURN = {STANCE.x, SWING.y, STANCE.z};
    const Point RETURN_STEP = {standing.x, SWING.y, standing.z};

    const Point first[]  = {STANCE, TURN, RETURN_STEP, standing};
    const Point second[] = {SWING, standing, SKIP, SKIP};
    const bool clockwise = currentMove == MOVE::ROTATION_CW;

    for (int i = 0; i < 4; i++) {
        const Point a = clockwise ? second[i] : first[i];
        const Point b = clockwise ? first[i] : second[i];
        moveLegs(a, b, b, a, speed, acc, true);

        delay(5);
        while (isMoving()) { delay(2); }
    }
}

void MotionManager::performRotationLoop2() {
    if (currentMove != MOVE::ROTATION_CW && currentMove != MOVE::ROTATION_ACW) return;

    constexpr uint32_t period = 480;

    const float angle = TWO_PI * (millis() % period) / period;
    const float swing = sinf(angle);
    const float lift = currentMove == MOVE::ROTATION_CW ? cosf(angle) : -cosf(angle);

    auto foot = [&](float up) -> Point {
        up = max(up, 0.0f);
        const float reach = 1 + 0.32f * up;
        return {(-5.03f + 1.63f * swing) * reach, (3.87f + 1.87f * swing) * reach, -0.45f + 0.53f * up, false};
    };

    const Point a = foot(lift), b = foot(-lift);
    moveLegs(a, b, b, a, 3400, 0, true);
}
