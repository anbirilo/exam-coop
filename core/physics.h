#ifndef GAMECORE_PHYSICS_H
#define GAMECORE_PHYSICS_H

#include <QChar>
#include <QPair>
#include <QSet>

#include "gamecore_global.h"
#include "level.h"
#include "types.h"

struct WorldState {
    PlayerState teacher;
    PlayerState student;
    QSet<QPair<int, int>> collected;
    bool gateOpen = false;
    int score = 0;
};

GAMECORE_EXPORT void stepPlayer(PlayerState& p, const InputState& in, const Level& lvl,
                                bool gateOpen, double dt);

GAMECORE_EXPORT bool isDeadly(Role role, QChar tile);

GAMECORE_EXPORT void stepWorld(WorldState& w, const InputState& teacherIn,
                               const InputState& studentIn, const Level& lvl, double dt);

GAMECORE_EXPORT bool isLevelComplete(const WorldState& w);

GAMECORE_EXPORT WorldState makeInitialState(const Level& lvl);

#endif
