#include "physics.h"

#include <cmath>

namespace {

constexpr double kEps = 1e-6;

bool isSolid(QChar tile, bool gateOpen)
{
    if (tile == QLatin1Char('#'))
        return true;
    if (tile == QLatin1Char('G'))
        return !gateOpen;
    return false;
}

int firstCol(const PlayerState& p) { return static_cast<int>(std::floor(p.x + kEps)); }
int lastCol(const PlayerState& p)  { return static_cast<int>(std::floor(p.x + kPlayerWidth - kEps)); }
int firstRow(const PlayerState& p) { return static_cast<int>(std::floor(p.y + kEps)); }
int lastRow(const PlayerState& p)  { return static_cast<int>(std::floor(p.y + kPlayerHeight - kEps)); }

bool rowHasSolid(const Level& lvl, int row, int c0, int c1, bool gateOpen)
{
    for (int c = c0; c <= c1; ++c) {
        if (isSolid(lvl.tileAt(c, row), gateOpen))
            return true;
    }
    return false;
}

bool colHasSolid(const Level& lvl, int col, int r0, int r1, bool gateOpen)
{
    for (int r = r0; r <= r1; ++r) {
        if (isSolid(lvl.tileAt(col, r), gateOpen))
            return true;
    }
    return false;
}

bool touchesTile(const PlayerState& p, const Level& lvl, QChar ch)
{
    const int c0 = firstCol(p);
    const int c1 = lastCol(p);
    const int r0 = firstRow(p);
    const int r1 = lastRow(p);
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            if (lvl.tileAt(c, r) == ch)
                return true;
        }
    }
    if (p.onGround) {

        const int r = static_cast<int>(std::lround(p.y + kPlayerHeight));
        for (int c = c0; c <= c1; ++c) {
            if (lvl.tileAt(c, r) == ch)
                return true;
        }
    }
    return false;
}

bool touchesDeadly(const PlayerState& p, const Level& lvl)
{
    const int c0 = firstCol(p);
    const int c1 = lastCol(p);
    const int r0 = firstRow(p);
    const int r1 = lastRow(p);
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            if (isDeadly(p.role, lvl.tileAt(c, r)))
                return true;
        }
    }
    if (p.onGround) {
        const int r = static_cast<int>(std::lround(p.y + kPlayerHeight));
        for (int c = c0; c <= c1; ++c) {
            if (isDeadly(p.role, lvl.tileAt(c, r)))
                return true;
        }
    }
    return false;
}

void collectCredits(const PlayerState& p, const Level& lvl, WorldState& w)
{
    const int c0 = firstCol(p);
    const int c1 = lastCol(p);
    const int r0 = firstRow(p);
    const int r1 = lastRow(p);
    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            if (lvl.tileAt(c, r) != QLatin1Char('*'))
                continue;
            const QPair<int, int> pos(c, r);
            if (!w.collected.contains(pos)) {
                w.collected.insert(pos);
                ++w.score;
            }
        }
    }
}

bool overlapsSolid(const PlayerState& p, const Level& lvl, bool gateOpen)
{
    for (int r = firstRow(p); r <= lastRow(p); ++r) {
        for (int c = firstCol(p); c <= lastCol(p); ++c) {
            if (isSolid(lvl.tileAt(c, r), gateOpen))
                return true;
        }
    }
    return false;
}

void pushOutOfClosedGates(PlayerState& p, const Level& lvl, bool gateOpen)
{
    if (gateOpen)
        return;
    for (int c = firstCol(p); c <= lastCol(p); ++c) {
        bool insideGate = false;
        for (int r = firstRow(p); r <= lastRow(p); ++r) {
            if (lvl.tileAt(c, r) == QLatin1Char('G')) {
                insideGate = true;
                break;
            }
        }
        if (!insideGate)
            continue;

        const bool leftNearer = p.x + kPlayerWidth / 2.0 < c + 0.5;
        PlayerState leftOut = p;
        PlayerState rightOut = p;
        leftOut.x = static_cast<double>(c) - kPlayerWidth - kEps;
        rightOut.x = static_cast<double>(c + 1) + kEps;
        const PlayerState& nearest = leftNearer ? leftOut : rightOut;
        const PlayerState& other = leftNearer ? rightOut : leftOut;
        if (!overlapsSolid(nearest, lvl, gateOpen))
            p = nearest;
        else if (!overlapsSolid(other, lvl, gateOpen))
            p = other;
        p.vx = 0.0;
    }
}

}

void stepPlayer(PlayerState& p, const InputState& in, const Level& lvl, bool gateOpen, double dt)
{

    p.vx = 0.0;
    if (in.left && !in.right)
        p.vx = -kMoveSpeed;
    if (in.right && !in.left)
        p.vx = kMoveSpeed;

    if (in.jump && p.onGround) {
        p.vy = -kJumpSpeed;
        p.onGround = false;
    }

    p.vy += kGravity * dt;
    if (p.vy > kMaxFallSpeed)
        p.vy = kMaxFallSpeed;

    if (p.vx != 0.0) {
        p.x += p.vx * dt;
        const int r0 = firstRow(p);
        const int r1 = lastRow(p);
        if (p.vx > 0.0) {
            const int c = lastCol(p);
            if (colHasSolid(lvl, c, r0, r1, gateOpen))
                p.x = static_cast<double>(c) - kPlayerWidth - kEps;
        } else {
            const int c = firstCol(p);
            if (colHasSolid(lvl, c, r0, r1, gateOpen))
                p.x = static_cast<double>(c + 1) + kEps;
        }
    }

    const double oldFeet = p.y + kPlayerHeight;
    p.y += p.vy * dt;
    const int c0 = firstCol(p);
    const int c1 = lastCol(p);
    p.onGround = false;
    if (p.vy > 0.0) {

        const double newFeet = p.y + kPlayerHeight;
        const int rBegin = static_cast<int>(std::floor(oldFeet + kEps));
        const int rEnd = static_cast<int>(std::floor(newFeet));
        for (int r = rBegin; r <= rEnd; ++r) {
            if (rowHasSolid(lvl, r, c0, c1, gateOpen)) {
                p.y = static_cast<double>(r) - kPlayerHeight - kEps;
                p.vy = 0.0;
                p.onGround = true;
                break;
            }
        }
    } else if (p.vy < 0.0) {

        const double oldHead = oldFeet - kPlayerHeight;
        const double newHead = p.y;
        const int rBegin = static_cast<int>(std::floor(newHead + kEps));
        const int rEnd = static_cast<int>(std::floor(oldHead - kEps));
        for (int r = rBegin; r <= rEnd; ++r) {
            if (rowHasSolid(lvl, r, c0, c1, gateOpen)) {
                p.y = static_cast<double>(r + 1) + kEps;
                p.vy = 0.0;
                break;
            }
        }
    }
}

bool isDeadly(Role role, QChar tile)
{

    if (tile == QLatin1Char('D'))
        return true;
    if (role == Role::Teacher)
        return tile == QLatin1Char('E');
    return tile == QLatin1Char('C');
}

void stepWorld(WorldState& w, const InputState& teacherIn, const InputState& studentIn,
               const Level& lvl, double dt)
{

    stepPlayer(w.teacher, teacherIn, lvl, w.gateOpen, dt);
    stepPlayer(w.student, studentIn, lvl, w.gateOpen, dt);

    w.gateOpen = touchesTile(w.teacher, lvl, QLatin1Char('B'))
              || touchesTile(w.student, lvl, QLatin1Char('B'));

    pushOutOfClosedGates(w.teacher, lvl, w.gateOpen);
    pushOutOfClosedGates(w.student, lvl, w.gateOpen);

    if (touchesDeadly(w.teacher, lvl))
        w.teacher.alive = false;
    if (touchesDeadly(w.student, lvl))
        w.student.alive = false;

    collectCredits(w.teacher, lvl, w);
    collectCredits(w.student, lvl, w);

    w.teacher.atExit = w.teacher.alive && touchesTile(w.teacher, lvl, QLatin1Char('T'));
    w.student.atExit = w.student.alive && touchesTile(w.student, lvl, QLatin1Char('S'));
}

bool isLevelComplete(const WorldState& w)
{
    return w.teacher.alive && w.student.alive && w.teacher.atExit && w.student.atExit;
}

WorldState makeInitialState(const Level& lvl)
{
    WorldState w;
    w.teacher = PlayerState{};
    w.teacher.role = Role::Teacher;
    const QPointF teacherSpawn = lvl.spawn(Role::Teacher);
    w.teacher.x = teacherSpawn.x();
    w.teacher.y = teacherSpawn.y();

    w.student = PlayerState{};
    w.student.role = Role::Student;
    const QPointF studentSpawn = lvl.spawn(Role::Student);
    w.student.x = studentSpawn.x();
    w.student.y = studentSpawn.y();

    w.collected.clear();
    w.gateOpen = false;
    w.score = 0;
    return w;
}
