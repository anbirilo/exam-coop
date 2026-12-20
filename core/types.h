#ifndef GAMECORE_TYPES_H
#define GAMECORE_TYPES_H

enum class Role {
    Teacher,
    Student
};

struct InputState {
    bool left = false;
    bool right = false;
    bool jump = false;
};

struct PlayerState {
    Role role = Role::Teacher;
    double x = 0.0;
    double y = 0.0;
    double vx = 0.0;
    double vy = 0.0;
    bool onGround = false;
    bool alive = true;
    bool atExit = false;
};

constexpr double kPlayerWidth = 0.8;
constexpr double kPlayerHeight = 0.9;

constexpr double kMoveSpeed = 5.0;
constexpr double kJumpSpeed = 11.0;
constexpr double kGravity = 30.0;
constexpr double kMaxFallSpeed = 20.0;

#endif
