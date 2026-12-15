#include <QtTest>

#include <QDir>

#include "level.h"

// Тесты загрузки и валидации уровней (Промпт 6, п.1)
class tst_level : public QObject {
    Q_OBJECT

private slots:
    void loadsValidLevel();
    void rejectsMissingTeacherSpawn();
    void rejectsJaggedGrid();
    void tileAtOutsideIsWall();
    void allLevelFilesAreValid();

private:
    // Валидный уровень 7x6 со спавнами, выходами и зачёткой
    static QStringList validRows()
    {
        return { QStringLiteral("#######"),
                 QStringLiteral("#t....#"),
                 QStringLiteral("#..*..#"),
                 QStringLiteral("#T...S#"),
                 QStringLiteral("#....s#"),
                 QStringLiteral("#######") };
    }
};

void tst_level::loadsValidLevel()
{
    Level level;
    QString error;
    const bool ok = Level::loadFromRows(validRows(), level, &error);
    QVERIFY2(ok, qPrintable(error));

    QCOMPARE(level.width(), 7);
    QCOMPARE(level.height(), 6);
    QVERIFY(qFuzzyCompare(level.spawn(Role::Teacher).x(), 1.1));
    QVERIFY(qFuzzyCompare(level.spawn(Role::Teacher).y(), 1.1));
    QVERIFY(qFuzzyCompare(level.spawn(Role::Student).x(), 5.1));
    QVERIFY(qFuzzyCompare(level.spawn(Role::Student).y(), 4.1));
    QCOMPARE(level.credits().size(), 1);
    QCOMPARE(level.credits().first(), QPoint(3, 2));
    QCOMPARE(level.rows(), validRows());
}

void tst_level::rejectsMissingTeacherSpawn()
{
    QStringList rows = validRows();
    rows[1] = QStringLiteral("#.....#"); // убираем 't'
    Level level;
    QString error;
    const bool ok = Level::loadFromRows(rows, level, &error);
    QVERIFY(!ok);
    QVERIFY2(!error.isEmpty(), "должен быть текст ошибки");
    QVERIFY(error.contains(QStringLiteral("t")));
}

void tst_level::rejectsJaggedGrid()
{
    const QStringList rows = { QStringLiteral("#####"), QStringLiteral("###") };
    Level level;
    QString error;
    QVERIFY(!Level::loadFromRows(rows, level, &error));
    QVERIFY2(!error.isEmpty(), "должен быть текст ошибки");
}

void tst_level::tileAtOutsideIsWall()
{
    Level level;
    QString error;
    QVERIFY(Level::loadFromRows(validRows(), level, &error));
    // Всё за границами считается стеной
    QCOMPARE(level.tileAt(-1, 0), QChar('#'));
    QCOMPARE(level.tileAt(0, -1), QChar('#'));
    QCOMPARE(level.tileAt(level.width(), 0), QChar('#'));
    QCOMPARE(level.tileAt(0, level.height()), QChar('#'));
    QCOMPARE(level.tileAt(100, 100), QChar('#'));
}

void tst_level::allLevelFilesAreValid()
{
    // Все уровни сессии лежат рядом с бинарниками (build/bin/levels)
    const QString dir = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("levels"));
    for (int i = 1; i <= 3; ++i) {
        Level level;
        QString error;
        const QString path = QStringLiteral("%1/level%2.txt").arg(dir).arg(i);
        const bool ok = Level::loadFromFile(path, level, &error);
        QVERIFY2(ok, QStringLiteral("%1: %2").arg(path, error).toUtf8().constData());
        QVERIFY2(level.width() >= 20 && level.height() >= 12,
                 qPrintable(QStringLiteral("%1: размер %2x%3 меньше 20x12")
                                .arg(path)
                                .arg(level.width())
                                .arg(level.height())));
    }
}

QTEST_MAIN(tst_level)
#include "tst_level.moc"
