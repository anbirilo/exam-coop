#include <QtTest>

#include <QDir>
#include <cmath>

#include "level.h"
#include "physics.h"

class tst_walkthrough23 : public QObject {
    Q_OBJECT

private slots:
    void level2CompletedByBot();
    void level3CompletedByBot();

private:
    static bool loadLevel(int index, Level& out)
    {
        const QString path = QDir(QCoreApplication::applicationDirPath())
                                 .filePath(QStringLiteral("levels/level%1.txt").arg(index));
        QString error;
        const bool ok = Level::loadFromFile(path, out, &error);
        if (!ok)
            qWarning() << error;
        return ok;
    }
};

namespace {

constexpr double kEps = 1e-6;

int firstCol(const PlayerState& p) { return static_cast<int>(std::floor(p.x + kEps)); }
int lastCol(const PlayerState& p) { return static_cast<int>(std::floor(p.x + kPlayerWidth - kEps)); }
int firstRow(const PlayerState& p) { return static_cast<int>(std::floor(p.y + kEps)); }
int lastRow(const PlayerState& p) { return static_cast<int>(std::floor(p.y + kPlayerHeight - kEps)); }
int feetRow(const PlayerState& p) { return static_cast<int>(std::lround(p.y + kPlayerHeight)); }

bool touches(const Level& lvl, const PlayerState& p, QChar ch)
{
    for (int r = firstRow(p); r <= lastRow(p); ++r)
        for (int c = firstCol(p); c <= lastCol(p); ++c)
            if (lvl.tileAt(c, r) == ch)
                return true;
    if (p.onGround) {
        const int r = feetRow(p);
        for (int c = firstCol(p); c <= lastCol(p); ++c)
            if (lvl.tileAt(c, r) == ch)
                return true;
    }
    return false;
}

bool deadlyAhead(const Level& lvl, const PlayerState& p, int aheadCol)
{
    if (isDeadly(p.role, lvl.tileAt(aheadCol, feetRow(p))))
        return true;
    for (int r = firstRow(p); r <= lastRow(p); ++r)
        if (isDeadly(p.role, lvl.tileAt(aheadCol, r)))
            return true;
    return false;
}

}

class Bot {
public:
    explicit Bot(Role role)
        : role_(role)
    {
    }

    InputState step(const Level& lvl, const WorldState& w)
    {
        const PlayerState& me = (role_ == Role::Teacher) ? w.teacher : w.student;
        const PlayerState& partner = (role_ == Role::Teacher) ? w.student : w.teacher;
        InputState in;

        const bool blocked = pressedRightPrev_ && onGroundPrev_
            && qAbs(me.x - prevX_) < 1e-4;
        prevX_ = me.x;

        if (!me.alive || me.atExit) {
            pressedRightPrev_ = false;
            return in;
        }

        if (partner.atExit) {
            phase_ = 1;
            if (me.onGround) {
                in.left = true;
                pressedRightPrev_ = false;
            }
            return in;
        }

        if (role_ == Role::Teacher && touches(lvl, me, QLatin1Char('B')))
            return in;

        const int aheadCol = lastCol(me) + 1;
        bool gateAhead = false;
        for (int r = firstRow(me); r <= lastRow(me); ++r)
            gateAhead = gateAhead || lvl.tileAt(aheadCol, r) == QLatin1Char('G');
        if (role_ == Role::Student && gateAhead && !w.gateOpen && me.onGround) {
            pressedRightPrev_ = false;
            return in;
        }

        if (me.onGround) {
            if (blocked) {
                in.jump = true;
                airHold_ = 12;
            } else {
                const double gapDist = static_cast<double>(aheadCol)
                    - (me.x + kPlayerWidth);
                if (deadlyAhead(lvl, me, aheadCol) && gapDist <= 0.85) {
                    in.jump = true;
                    airHold_ = 24;
                } else {
                    in.right = true;
                }
            }
        }
        if (airHold_ > 0) {
            in.right = true;
            --airHold_;
        }
        pressedRightPrev_ = in.right;
        onGroundPrev_ = me.onGround;
        return in;
    }

private:
    Role role_;
    int phase_ = 0;
    int airHold_ = 0;
    double prevX_ = 0.0;
    bool pressedRightPrev_ = false;
    bool onGroundPrev_ = false;
};

void tst_walkthrough23::level2CompletedByBot()
{
    Level level;
    QVERIFY2(loadLevel(2, level), "уровень 2 должен загружаться");

    WorldState world = makeInitialState(level);
    Bot teacher(Role::Teacher);
    Bot student(Role::Student);
    const double dt = 1.0 / 30.0;

    int ticks = 0;
    for (; ticks < 2000 && !isLevelComplete(world); ++ticks)
        stepWorld(world, teacher.step(level, world), student.step(level, world), level, dt);

    QVERIFY2(isLevelComplete(world),
             "уровень 2 должен быть пройден ботом за 2000 тиков");
    QVERIFY(world.teacher.alive);
    QVERIFY(world.student.alive);
    QVERIFY2(ticks < 2000, qPrintable(QStringLiteral("пройдено за %1 тиков").arg(ticks)));
}

void tst_walkthrough23::level3CompletedByBot()
{
    Level level;
    QVERIFY2(loadLevel(3, level), "уровень 3 должен загружаться");

    WorldState world = makeInitialState(level);
    Bot teacher(Role::Teacher);
    Bot student(Role::Student);
    const double dt = 1.0 / 30.0;

    int ticks = 0;
    for (; ticks < 4000 && !isLevelComplete(world); ++ticks)
        stepWorld(world, teacher.step(level, world), student.step(level, world), level, dt);

    QVERIFY2(isLevelComplete(world),
             "уровень 3 должен быть пройден ботом за 4000 тиков");
    QVERIFY(world.teacher.alive);
    QVERIFY(world.student.alive);
    QVERIFY(world.score >= 2);
    QVERIFY2(ticks < 4000, qPrintable(QStringLiteral("пройдено за %1 тиков").arg(ticks)));
}

QTEST_MAIN(tst_walkthrough23)
#include "tst_walkthrough23.moc"
