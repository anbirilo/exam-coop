#include <QtTest>

#include "level.h"
#include "physics.h"

// Тесты физики и правил мира (Промпт 6, п.2)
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

    // Уровень 7x6: спавн преподавателя в воздухе (под ним пусто)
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

    // Уровень 10x3 с полом во втором ряду: кнопка и ворота на линии тел
    static bool loadGateLevel(Level& out)
    {
        return loadRows({ "##########", "#tT.B.GSs#", "##########" }, out);
    }

    // Уровень 10x3 с зачёткой
    static bool loadCreditLevel(Level& out)
    {
        return loadRows({ "##########", "#t.*.T.Ss#", "##########" }, out);
    }

    // Ставит игрока на пол (feet на границе ряда floorRow)
    static void placeOnFloor(PlayerState& player, double x, int floorRow)
    {
        player.x = x;
        player.y = static_cast<double>(floorRow) - kPlayerHeight;
        player.vx = player.vy = 0.0;
        player.onGround = false;
    }

    // Падает, пока не приземлится (не более 100 тиков)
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

    // Спавн в воздухе: под ним пусто, игрок падает под гравитацией
    QVERIFY(!world.teacher.onGround);
    settle(world, level);

    QVERIFY(world.teacher.onGround);
    // Пол — нижний ряд '#' (строка 5): ноги на его верхней границе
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

    // Прыжок с земли
    InputState jump;
    jump.jump = true;
    stepWorld(world, jump, InputState{}, level, 1.0 / 30.0);
    QVERIFY(!world.teacher.onGround);
    QVERIFY(world.teacher.vy < -9.5); // -11 плюс гравитация тика

    // Повторный прыжок в воздухе игнорируется: скорость лишь продолжает
    // расти (около -9), а не сбрасывается до -10 повторным прыжком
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

    // Левая стена — колонка 0: игрок упирается, но не проходит сквозь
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

    // Правая стена — колонка 7: правый край тела не заходит в неё
    QVERIFY(world.teacher.x < 6.3);
    QVERIFY(world.teacher.x > 5.0);
}

void tst_physics::isDeadlyTable()
{
    // Полная таблица опасностей из Промпта 0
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

    // Студент идёт влево: закрытые ворота (колонка 6) его останавливают
    InputState studentLeft;
    studentLeft.left = true;
    bool gateSeenOpen = false;
    for (int tick = 0; tick < 90; ++tick) {
        InputState teacherInput;
        if (!gateSeenOpen)
            teacherInput.right = true; // учитель идёт к кнопке B (колонка 4)
        stepWorld(world, teacherInput, studentLeft, level, dt);
        gateSeenOpen = gateSeenOpen || world.gateOpen;
        if (world.gateOpen && world.student.x < 6.0)
            break;
    }

    // Учитель стоит на кнопке — ворота открыты, студент прошёл сквозь них
    QVERIFY(gateSeenOpen);
    QVERIFY(world.gateOpen);
    QVERIFY(world.teacher.x > 3.0 && world.teacher.x < 5.0); // на кнопке
    QVERIFY(world.student.x < 6.0);                          // прошёл ворота
}

void tst_physics::creditCollectedOnce()
{
    Level level;
    QVERIFY(loadCreditLevel(level));
    WorldState world = makeInitialState(level);
    placeOnFloor(world.teacher, 3.1, 2); // тело перекрывает '*' (3,1)
    settle(world, level);

    stepWorld(world, InputState{}, InputState{}, level, 1.0 / 30.0);
    QCOMPARE(world.score, 1);
    QCOMPARE(world.collected.size(), 1);
    QVERIFY(world.collected.contains(qMakePair(3, 1)));

    // Повторный тик на той же клетке не добавляет вторую зачётку
    stepWorld(world, InputState{}, InputState{}, level, 1.0 / 30.0);
    QCOMPARE(world.score, 1);
}

void tst_physics::levelCompleteRequiresBothPlayers()
{
    Level level;
    QVERIFY(loadGateLevel(level));
    WorldState world = makeInitialState(level);
    const double dt = 1.0 / 30.0;

    // Только преподаватель на своём выходе
    placeOnFloor(world.teacher, 2.1, 2); // перекрывает 'T' (2,1)
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(world.teacher.atExit);
    QVERIFY(!world.student.atExit);
    QVERIFY(!isLevelComplete(world));

    // Оба на своих выходах
    placeOnFloor(world.student, 7.1, 2); // перекрывает 'S' (7,1)
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(world.student.atExit);
    QVERIFY(isLevelComplete(world));

    // Преподаватель уходит с выхода — уровень больше не пройден
    placeOnFloor(world.teacher, 4.2, 2);
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(!isLevelComplete(world));
}

// Из аудита: ворота, закрывшиеся с игроком в проёме, выталкивают его наружу
void tst_physics::gateClosingPushesPlayerOut()
{
    Level level;
    QVERIFY(loadGateLevel(level));
    WorldState world = makeInitialState(level);
    const double dt = 1.0 / 30.0;

    // Учитель на кнопке 'B' (4,1) — ворота открыты
    placeOnFloor(world.teacher, 4.1, 2);
    // Студент стоит в проёме ворот (колонка 6)
    placeOnFloor(world.student, 6.3, 2);
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(world.gateOpen);

    // Учитель уходит с кнопки — ворота закрываются
    placeOnFloor(world.teacher, 2.1, 2);
    stepWorld(world, InputState{}, InputState{}, level, dt);
    QVERIFY(!world.gateOpen);

    // Студент вытолкнут из проёма (ближайшая сторона — вправо) и жив
    QVERIFY2(world.student.x > 6.9 && world.student.x < 7.5,
             qPrintable(QStringLiteral("x=%1").arg(world.student.x)));
    QVERIFY(world.student.alive);
}

QTEST_MAIN(tst_physics)
#include "tst_physics.moc"
