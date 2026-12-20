#include <QtTest>

#include "level.h"
#include "physics.h"

class tst_physics : public QObject {
    Q_OBJECT

private slots:
    void fallsAndLandsOnFloor();
    void jumpOnlyFromGround();
    void wallBlocksLeft();
    void wallBlocksRight();
    void isDeadlyTable();
    void gateBlocksUntilButtonPressed();
    void gateClosingPushesPlayerOut();
    void creditCollectedOnce();
    void levelCompleteRequiresBothPlayers();

private:
    static bool loadRows(std::initializer_list<const char*> rows, Level& out)
    {
        QStringList list;
        for (const char* row : rows)
            list << QString::fromLatin1(row);
        QString error;
        const bool ok = Level::loadFromRows(list, out, &error);
        if (!ok)
            qWarning() << error;
        return ok;
    }

    static bool loadFallLevel(Level& out)
    {
        return loadRows({ "#######",
                           "#t....#",
                           "#.....#",
                           "#.....#",
                           "#T..sS#",
                           "#######" },
                         out);
    }

    static bool loadGateLevel(Level& out)
    {
        return loadRows({ "##########", "#tT.B.GSs#", "##########" }, out);
    }

    static bool loadCreditLevel(Level& out)
    {
        return loadRows({ "##########", "#t.*.T.Ss#", "##########" }, out);
    }

    static void placeOnFloor(PlayerState& player, double x, int floorRow)
    {
        player.x = x;
        player.y = static_cast<double>(floorRow) - kPlayerHeight;
        player.vx = player.vy = 0.0;
        player.onGround = false;
    }

    static void settle(WorldState& world, const Level& level)
    {
        const double dt = 1.0 / 30.0;
        for (int tick = 0; tick < 100 && !world.teacher.onGround; ++tick)
            stepWorld(world, InputState{}, InputState{}, level, dt);
    }
};

void tst_physics::fallsAndLandsOnFloor()
{
    Level level;
    QVERIFY(loadFallLevel(level));
    WorldState world = makeInitialState(level);

    QVERIFY(!world.teacher.onGround);
    settle(world, level);

    QVERIFY(world.teacher.onGround);

    QVERIFY(qAbs(world.teacher.y - (5.0 - kPlayerHeight)) < 0.001);
    QVERIFY(world.teacher.alive);
}

void tst_physics::jumpOnlyFromGround()
{
    Level level;
    QVERIFY(loadFallLevel(level));
    WorldState world = makeInitialState(level);
    settle(world, level);
    QVERIFY(world.teacher.onGround);

    InputState jump;
    jump.jump = true;
    stepWorld(world, jump, InputState{}, level, 1.0 / 30.0);
    QVERIFY(!world.teacher.onGround);
    QVERIFY(world.teacher.vy < -9.5);

    stepWorld(world, jump, InputState{}, level, 1.0 / 30.0);
    QVERIFY(world.teacher.vy > -9.5);
}

void tst_physics::wallBlocksLeft()
{
    Level level;
    QVERIFY(loadRows({ "########", "#t....s#", "#T....S#", "########" }, level));
    WorldState world = makeInitialState(level);
    placeOnFloor(world.teacher, 1.1, 3);
    settle(world, level);

    InputState left;
    left.left = true;
    for (int tick = 0; tick < 25; ++tick)
        stepWorld(world, left, InputState{}, level, 1.0 / 30.0);

    QVERIFY(world.teacher.x > 0.99);
    QVERIFY(world.teacher.x < 1.5);
}

void tst_physics::wallBlocksRight()
{
    Level level;
    QVERIFY(loadRows({ "########", "#t....s#", "#T....S#", "########" }, level));
    WorldState world = makeInitialState(level);
    placeOnFloor(world.teacher, 6.0, 3);
    settle(world, level);

    InputState right;
    right.right = true;
    for (int tick = 0; tick < 40; ++tick)
        stepWorld(world, right, InputState{}, level, 1.0 / 30.0);

    QVERIFY(world.teacher.x < 6.3);
    QVERIFY(world.teacher.x > 5.0);
}

void tst_physics::isDeadlyTable()
{

    QVERIFY(!isDeadly(Role::Teacher, QLatin1Char('C')));
    QVERIFY(isDeadly(Role::Teacher, QLatin1Char('E')));
    QVERIFY(isDeadly(Role::Teacher, QLatin1Char('D')));
    QVERIFY(!isDeadly(Role::Teacher, QLatin1Char('.')));
    QVERIFY(isDeadly(Role::Student, QLatin1Char('C')));
    QVERIFY(!isDeadly(Role::Student, QLatin1Char('E')));
    QVERIFY(isDeadly(Role::Student, QLatin1Char('D')));
    QVERIFY(!isDeadly(Role::Student, QLatin1Char('.')));
}

void tst_physics::gateBlocksUntilButtonPressed()
{
    Level level;
    QVERIFY(loadGateLevel(level));
    WorldState world = makeInitialState(level);
    const double dt = 1.0 / 30.0;

    InputState studentLeft;
    studentLeft.left = true;
    bool gateSeenOpen = false;
    for (int tick = 0; tick < 90; ++tick) {
        InputState teacherInput;
        if (!gateSeenOpen)
            teacherInput.right = true;
        stepWorld(world, teacherInput, studentLeft, level, dt);
        gateSeenOpen = gateSeenOpen || world.gateOpen;
        if (world.gateOpen && world.student.x < 6.0)
            break;
    }

    QVERIFY(gateSeenOpen);
    QVERIFY(world.gateOpen);
    QVERIFY(world.teacher.x > 3.0 && world.teacher.x < 5.0);
    QVERIFY(world.student.x < 6.0);
}

void tst_physics::creditCollectedOnce()
{
    Level level;
    QVERIFY(loadCreditLevel(level));
    WorldState world = makeInitialState(level);
    placeOnFloor(world.teacher, 3.1, 2);
    settle(world, level);

    stepWorld(world, InputState{}, InputState{}, level, 1.0 / 30.0);
    QCOMPARE(world.score, 1);
    QCOMPARE(world.collected.size(), 1);
    QVERIFY(world.collected.contains(qMakePair(3, 1)));

    stepWorld(world, InputState{}, InputState{}, level, 1.0 / 30.0);
    QCOMPARE(world.score, 1);
}

void tst_physics::levelCompleteRequiresBothPlayers()
{
    Level level;
    QVERIFY(loadGateLevel(level));
    WorldState world = makeInitialState(level);
    const double dt = 1.0 / 30.0;

    placeOnFloor(world.teacher, 2.1, 2);
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(world.teacher.atExit);
    QVERIFY(!world.student.atExit);
    QVERIFY(!isLevelComplete(world));

    placeOnFloor(world.student, 7.1, 2);
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(world.student.atExit);
    QVERIFY(isLevelComplete(world));

    placeOnFloor(world.teacher, 4.2, 2);
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(!isLevelComplete(world));
}

void tst_physics::gateClosingPushesPlayerOut()
{
    Level level;
    QVERIFY(loadGateLevel(level));
    WorldState world = makeInitialState(level);
    const double dt = 1.0 / 30.0;

    placeOnFloor(world.teacher, 4.1, 2);

    placeOnFloor(world.student, 6.3, 2);
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(world.gateOpen);

    placeOnFloor(world.teacher, 2.1, 2);
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(!world.gateOpen);

    QVERIFY2(world.student.x > 6.9 && world.student.x < 7.5,
             qPrintable(QStringLiteral("x=%1").arg(world.student.x)));
    QVERIFY(world.student.alive);
}

QTEST_MAIN(tst_physics)
#include "tst_physics.moc"
