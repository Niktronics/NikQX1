#include "motion_manager.h"
#include <cmath>

void MotionManager::moveLeg(LEG leg, float x, float y, float z, int speed, int acc, bool useLegReference) {

    int legInt = static_cast<int>(leg);
    if (legInt >= 4) return;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return;
    bool mirror = legInt % 2 == 0;

    uint8_t idLower = legInt * 2 + 1;
    uint8_t idUpper = legInt * 2 + 2;

    if (useLegReference) {
        toLegReference(leg, x, y);
    }

    short posUpper = 0, posLower = 0;

    if (!InverseKinematics::calcIK(posUpper, posLower, x, y, z, mirror)) {
        LOG("Attenzione: posizione fuori portata, spostamento al limite possibile");
    }

    uint8_t ids[2] = { idUpper, idLower };
    short positions[2] = { posUpper, posLower };
    sm.moveServos(ids, 2, positions, speed, acc);
}

void MotionManager::moveLeg(LEG leg, Point p, int speed, int acc, bool useLegReference) {
    if (!p.skip) moveLeg(leg, p.x, p.y, p.z, speed, acc, useLegReference);
}

void MotionManager::moveAllLegs(float x, float y, float z, int speed, int acc, bool useLegReference) {
    moveAllLegs({x, y, z}, speed, acc, useLegReference);
}

void MotionManager::moveAllLegs(Point point, int speed, int acc, bool useLegReference) {
    moveLegs(point, point, point, point, speed, acc, useLegReference);
}

bool MotionManager::moveLegs(Point fr, Point fl, Point rr, Point rl, int speed, int acc, bool useLegReference) {
    Point legs[] = {fr, fl, rr, rl};
    uint8_t ids[8];
    short positions[8];
    int count = 0;

    for (int leg = 0; leg < 4; leg++) {
        Point& p = legs[leg];
        if (p.skip) continue;
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) return false;
        if (useLegReference) toLegReference(static_cast<LEG>(leg), p.x, p.y);

        ids[count] = leg * 2 + 2;
        ids[count + 1] = leg * 2 + 1;
        if (!InverseKinematics::calcIK(positions[count], positions[count + 1], p.x, p.y, p.z, leg % 2 == 0)) {
            LOG("Attenzione: posizione fuori portata, spostamento al limite possibile");
        }
        count += 2;
    }

    if (count == 0) return false;
    sm.moveServos(ids, count, positions, speed, acc);
    return true;
}

void MotionManager::toLegReference(LEG leg, float& x, float& y) {
    switch (leg) {
        case LEG::FL: x = -x; break;
        case LEG::RR: y = -y; break;
        case LEG::RL: x = -x; y = -y; break;
        case LEG::FR: break;
    }
}

void MotionManager::debugFK(bool torque, FRAME frame) {
    for (int legInt = 0; legInt < 4; legInt++) {
        debugFK(static_cast<LEG>(legInt), torque, frame);
    }
}

void MotionManager::debugFK(LEG leg, bool torque, FRAME frame) {
    static const char* legNames[4] = { "FR", "FL", "RR", "RL" };

    int legInt = static_cast<int>(leg);
    bool mirror = legInt % 2 == 0;

    uint8_t idLower = legInt * 2 + 1;
    uint8_t idUpper = legInt * 2 + 2;

    sm.setTorque(idUpper, torque);
    sm.setTorque(idLower, torque);

    short posUpper = (short)sm.readPos(idUpper);
    short posLower = (short)sm.readPos(idLower);

    float x, y, z;
    InverseKinematics::calcFK(posUpper, posLower, x, y, z, mirror);

    const char* frameName = (frame == FRAME::BODY) ? "BODY" : "LEG";
    if (frame == FRAME::BODY) {
        switch (leg) {
            case LEG::FL: x = -x; break;
            case LEG::RR: y = -y; break;
            case LEG::RL: x = -x; y = -y; break;
            case LEG::FR: break;
        }
    }
    LOGF("LEG %s [%s] -> x: %.2f, y: %.2f, z: %.2f (posUpper: %d, posLower: %d)\n",
         legNames[legInt], frameName, x, y, z, posUpper, posLower);
}

void MotionManager::debugPower(LEG leg, bool torque) {
    static const char* legNames[4] = { "FR", "FL", "RR", "RL" };

    int legInt = static_cast<int>(leg);

    uint8_t idLower = legInt * 2 + 1;
    uint8_t idUpper = legInt * 2 + 2;

    if (torque) {
        sm.setTorque(idUpper, torque);
        sm.setTorque(idLower, torque);
    }

    int loadUpper = sm.readLoad(idUpper);
    int loadLower = sm.readLoad(idLower);
    int currUpper = sm.readCurrent(idUpper);
    int currLower = sm.readCurrent(idLower);
    int voltUpper = sm.readVoltage(idUpper);
    int voltLower = sm.readVoltage(idLower);

    LOGF("LEG %s [servo %d UPPER] load: %.1f%% (dir %+d), current: %d mA, voltage: %.2f V\n",
         legNames[legInt], idUpper, loadUpper / 10.0f, loadUpper, currUpper, voltUpper / 10.0f);
    LOGF("LEG %s [servo %d LOWER] load: %.1f%% (dir %+d), current: %d mA, voltage: %.2f V\n",
         legNames[legInt], idLower, loadLower / 10.0f, loadLower, currLower, voltLower / 10.0f);
}

void MotionManager::debugPower(bool torque) {
    for (int legInt = 0; legInt < 4; legInt++) {
        debugPower(static_cast<LEG>(legInt), torque);
    }
}


void MotionManager::readPos(LEG leg, short& posUpper, short& posLower) {
    int legInt = static_cast<int>(leg);

    uint8_t idLower = legInt * 2 + 1;
    uint8_t idUpper = legInt * 2 + 2;

    posUpper = (short)sm.readPos(idUpper);
    posLower = (short)sm.readPos(idLower);
}

void MotionManager::readPos(LEG leg, float& x, float& y, float& z) {
    int legInt = static_cast<int>(leg);
    bool mirror = legInt % 2 == 0;

    short posUpper, posLower;
    readPos(leg, posUpper, posLower);

    InverseKinematics::calcFK(posUpper, posLower, x, y, z, mirror);
}

bool MotionManager::isMoving(LEG leg) {
    int legInt = static_cast<int>(leg);

    uint8_t idLower = legInt * 2 + 1;
    uint8_t idUpper = legInt * 2 + 2;

    return sm.isMoving(idUpper) || sm.isMoving(idLower);
}

bool MotionManager::isMoving() {
    for (int legInt = 0; legInt < 4; legInt++) {
        if (isMoving(static_cast<LEG>(legInt))) return true;
    }
    return false;
}

void MotionManager::perform(MOVE move, int speed, int acc) {
    if (move == MOVE::NO_COMMAND) return;
    initialized = true;
    fastWalking = move == MOVE::WALKING_F_FAST || move == MOVE::WALKING_B_FAST;
    if (fastWalking) move = move == MOVE::WALKING_F_FAST ? MOVE::WALKING_F : MOVE::WALKING_B;
    if (move != walkingDirection) walkingDirection = MOVE::NONE;
    const bool wasWalking = currentMove != MOVE::NONE;
    currentMove = move;
    switch (move) {
        case MOVE::WAVE: performWave(speed, acc); break;
        case MOVE::OCTOPUS: performOctopus(speed, acc); break;
        case MOVE::STANDING: performStanding(speed, acc); break;
        case MOVE::LIE_DOWN: performLieDown(speed, acc); break;
        case MOVE::PURRING: performPurring(speed, acc); break;
        case MOVE::SWIMMING: performSwimming(speed, acc); break;
        case MOVE::PUSHUPS: performPushups(speed, acc); break;
        case MOVE::HAPPY_DANCE:
        case MOVE::CURIOUS_TILT:
            moveAllLegs(standing, 800, 70, true);
            animationStep = 0;
            lastAnimationStep = millis();
            return;
        case MOVE::WALKING_F:
        case MOVE::WALKING_B:
        case MOVE::ROTATION_CW:
        case MOVE::ROTATION_ACW: return;
        case MOVE::NONE: if (wasWalking) performStanding(speed, acc); break;
        case MOVE::FORCE_STOP: forceStop(); return;
        default: LOG("Move inesistente"); break;
    }
    currentMove = MOVE::NONE;
}

void MotionManager::forceStop() {
    initialized = true;
    currentMove = walkingDirection = MOVE::NONE;
    sm.stopAllServos();
}

void MotionManager::loop() {
    if (!initialized) {
        moveAllLegs(standing, 3400, 0, true);
        initialized = true;
    }

    if (currentMove == MOVE::HAPPY_DANCE || currentMove == MOVE::CURIOUS_TILT) {
        updateAnimation();
        return;
    }
    performWalkingLoop2();
    performRotationLoop2();
}
