#pragma once
#include <cstdint>
#include <shared/commands.h>
#include <inverse_kinematics.h>
#include <servo_manager.h>
#include <Arduino.h>

class MotionManager {
    public:
        MotionManager(ServoManager& servoManager) : sm(servoManager) {}

        enum class LEG : uint8_t { FR, FL, RR, RL };
        using MOVE = ::MOVE;

        struct Point {
            float x, y, z;
            bool skip;
        };

        const Point SKIP = {0, 0, 0, true};
        const Point standing = {-5.03f, 3.87f, -0.57f};
        MOVE currentMove = MOVE::NONE;

        void moveLeg(LEG leg, float x, float y, float z, int speed, int acc, bool useLegReference = false);
        void moveAllLegs(float x, float y, float z, int speed, int acc, bool useLegReference = false);
        void moveLeg(LEG leg, Point point, int speed, int acc, bool useLegReference = false);
        void moveAllLegs(Point point, int speed, int acc, bool useLegReference = false);

        bool moveLegs(Point fr, Point fl, Point rr, Point rl, int speed, int acc, bool useLegReference = false);

        void perform(MOVE move, int speed = 0, int acc = 0);

        void forceStop();

        enum class FRAME : uint8_t { LEG, BODY };
        void debugFK(bool torque = false, FRAME frame = FRAME::BODY);
        void debugFK(LEG leg, bool torque = false, FRAME frame = FRAME::BODY);

        void debugPower(bool torque = false);
        void debugPower(LEG leg, bool torque = false);

        void readPos(LEG leg, float& x, float& y, float& z);
        void readPos(LEG leg, short& posUpper, short& posLower);

        bool isMoving(LEG leg);
        bool isMoving();

        void loop();

    private:
        ServoManager& sm;

        MOVE walkingDirection = MOVE::NONE;
        bool fastWalking = false;
        bool initialized = false;
        uint8_t animationStep = 0;
        uint32_t lastAnimationStep = 0;
        bool animationMoving = false;
        int animationSpeed = 0;
        int animationAcc = 0;

        void toLegReference(LEG leg, float& x, float& y);
        bool waitForMove();
        bool waitForMove(LEG leg);
        void performStanding(int speed, int acc);
        void performLieDown(int speed, int acc);
        void performWave(int speed, int acc);
        void performOctopus(int speed, int acc);
        void performPurring(int speed, int acc);
        void performSwimming(int speed, int acc);
        void performPushups(int speed, int acc);
        void performHappyDance();
        void performCuriousTilt();
        void performWalkingLoop();
        void performWalkingLoop2();
        void performRotationLoop();
        void performRotationLoop2();

};
