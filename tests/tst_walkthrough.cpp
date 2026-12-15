#include <QtTest>

#include <QDir>

#include "level.h"
#include "physics.h"

// Интеграционный тест проходимости (Промпт 6, п.6): уровень 1 проходится
// скриптованным вводом без сети. Если проходимость нарушена, тест падает —
// подгонять ввод под сломанную геометрию нельзя.
class tst_walkthrough : public QObject {
    Q_OBJECT

private slots:
    void level1CompletedByScriptedInput();
};

void tst_walkthrough::level1CompletedByScriptedInput()
{
    Level level;
    QString error;
    const QString path = QDir(QCoreApplication::applicationDirPath())
                             .filePath(QStringLiteral("levels/level1.txt"));
    QVERIFY2(Level::loadFromFile(path, level, &error), qPrintable(error));

    WorldState world = makeInitialState(level);
    const double dt = 1.0 / 30.0;

    // Скрипт ввода:
    //  - преподаватель идёт влево к выходу T (кофе для него безопасен),
    //    по пути прыгает на колонках 11 и 4, чтобы собрать зачётки;
    //    в полёте горизонталь не задаём, чтобы не перелететь выход;
    //  - студент идёт вправо к выходу S (энергетик для него безопасен).
    bool jumpedCredit11 = false;
    bool jumpedCredit4 = false;
    int ticks = 0;
    for (; ticks < 600 && !isLevelComplete(world); ++ticks) {
        InputState teacherInput;
        InputState studentInput;
        if (!world.teacher.atExit) {
            if (world.teacher.onGround) {
                teacherInput.left = true;
                const double x = world.teacher.x;
                if (!jumpedCredit11 && x < 11.5 && x > 10.6) {
                    teacherInput.jump = true;
                    jumpedCredit11 = true;
                } else if (!jumpedCredit4 && x < 4.9 && x > 3.5) {
                    teacherInput.jump = true;
                    jumpedCredit4 = true;
                }
            }
            // в воздухе: ввод не меняется, прыжок не дублируется
        }
        if (!world.student.atExit)
            studentInput.right = true;

        stepWorld(world, teacherInput, studentInput, level, dt);
    }

    QVERIFY2(isLevelComplete(world),
             "уровень 1 должен быть пройден скриптованным вводом за 600 тиков");
    QCOMPARE(world.score, 2); // обе зачётки уровня собраны прыжками
    QVERIFY(world.teacher.alive);
    QVERIFY(world.student.alive);
    QVERIFY2(ticks < 600, qPrintable(QStringLiteral("пройдено за %1 тиков").arg(ticks)));
}

QTEST_MAIN(tst_walkthrough)
#include "tst_walkthrough.moc"
