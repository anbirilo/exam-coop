#ifndef GAMECORE_PHYSICS_H
#define GAMECORE_PHYSICS_H

#include <QChar>
#include <QPair>
#include <QSet>

#include "gamecore_global.h"
#include "level.h"
#include "types.h"

// Полное состояние мира одного уровня; сервер хранит его между тиками
struct WorldState {
    PlayerState teacher;
    PlayerState student;
    QSet<QPair<int, int>> collected; // собранные зачётки: (колонка, строка)
    bool gateOpen = false;           // открыты ли ворота 'G'
    int score = 0;                   // сколько зачёток собрано
};

// Шаг физики одного игрока: движение по вводу, прыжок только с земли,
// гравитация, коллизии по осям отдельно (сначала X, потом Y)
// с тайлами '#' и закрытыми 'G'.
GAMECORE_EXPORT void stepPlayer(PlayerState& p, const InputState& in, const Level& lvl,
                                bool gateOpen, double dt);

// Опасен ли тайл для роли: 'C' — студенту, 'E' — преподавателю, 'D' — обоим
GAMECORE_EXPORT bool isDeadly(Role role, QChar tile);

// Один игровой тик: физика обоих игроков, кнопка/ворота, смерть от опасных
// тайлов, сбор '*', определение выхода. Смерть любого игрока = перезапуск
// уровня (сервер вызывает makeInitialState).
GAMECORE_EXPORT void stepWorld(WorldState& w, const InputState& teacherIn,
                               const InputState& studentIn, const Level& lvl, double dt);

// Уровень пройден: оба живы и одновременно на своих выходах
GAMECORE_EXPORT bool isLevelComplete(const WorldState& w);

// Начальное состояние мира: игроки на спавнах, счёт и ворота сброшены
GAMECORE_EXPORT WorldState makeInitialState(const Level& lvl);

#endif // GAMECORE_PHYSICS_H
