#ifndef GAMECORE_TYPES_H
#define GAMECORE_TYPES_H

// Базовые типы игровой логики. Только данные, без зависимостей от Qt,
// чтобы физику можно было считать на сервере и проверять в тестах.

// Роль игрока в кооперативе «Преподаватель и Студент»
enum class Role {
    Teacher,
    Student
};

// Состояние ввода одного игрока (клиент шлёт только это)
struct InputState {
    bool left = false;
    bool right = false;
    bool jump = false;
};

// Состояние одного игрока в мире.
// Координаты в тайлах, (x, y) — левый верхний угол тела.
struct PlayerState {
    Role role = Role::Teacher;
    double x = 0.0;
    double y = 0.0;
    double vx = 0.0;
    double vy = 0.0;
    bool onGround = false; // стоит на твёрдой поверхности
    bool alive = true;     // коснулся опасного тайла — погиб
    bool atExit = false;   // стоит на своём выходе
};

// Размеры игрока в тайлах (ширина x высота)
constexpr double kPlayerWidth = 0.8;
constexpr double kPlayerHeight = 0.9;

// Физические константы (тайлы в секунду), подобраны под сетку 30 Гц
constexpr double kMoveSpeed = 5.0;    // горизонтальная скорость
constexpr double kJumpSpeed = 11.0;   // начальная скорость прыжка (вверх)
constexpr double kGravity = 30.0;     // ускорение свободного падения
constexpr double kMaxFallSpeed = 20.0; // предел скорости падения

#endif // GAMECORE_TYPES_H
