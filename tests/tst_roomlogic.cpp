#include <QtTest>

#include <QDir>
#include <QJsonDocument>
#include <QSignalSpy>

#include "gameroom.h"

Q_DECLARE_METATYPE(Role)

// Тесты логики комнаты сервера без сокетов (Промпт 6, п.5).
// Комната сообщает исходящие сообщения сигналом outgoing — ловим их QSignalSpy.
class tst_roomlogic : public QObject {
    Q_OBJECT

private slots:
    void rolesAssignedByJoinOrder();
    void helloFlowSendsLobbyWelcomeLevel();
    void unknownAndEarlyMessagesIgnored();
    void restartReloadsLevel();

private:
    static QJsonObject helloMessage(const QString& name)
    {
        return QJsonObject{ { QStringLiteral("type"), QStringLiteral("hello") },
                            { QStringLiteral("name"), name } };
    }

    static QJsonObject inputMessage(bool left, bool right, bool jump)
    {
        return QJsonObject{ { QStringLiteral("type"), QStringLiteral("input") },
                            { QStringLiteral("left"), left },
                            { QStringLiteral("right"), right },
                            { QStringLiteral("jump"), jump } };
    }

    // Ищет в шпионе сообщение заданного типа для заданной роли
    static bool hasMessage(const QSignalSpy& spy, Role target, const QString& type)
    {
        for (const QList<QVariant>& call : spy) {
            if (call.at(0).value<Role>() == target
                && call.at(1).value<QJsonObject>()
                       .value(QStringLiteral("type"))
                       .toString()
                   == type) {
                return true;
            }
        }
        return false;
    }

    static int countMessages(const QSignalSpy& spy, Role target, const QString& type)
    {
        int n = 0;
        for (const QList<QVariant>& call : spy) {
            if (call.at(0).value<Role>() == target
                && call.at(1).value<QJsonObject>()
                       .value(QStringLiteral("type"))
                       .toString()
                   == type) {
                ++n;
            }
        }
        return n;
    }

    static QString levelsDir()
    {
        return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("levels"));
    }
};

void tst_roomlogic::rolesAssignedByJoinOrder()
{
    GameRoom room;
    // Первый подключившийся — Teacher, второй — Student, третий получает отказ
    QCOMPARE(room.join(QStringLiteral("Anna")), GameRoom::JoinResult::JoinedTeacher);
    QCOMPARE(room.join(QStringLiteral("Boris")), GameRoom::JoinResult::JoinedStudent);
    QCOMPARE(room.join(QStringLiteral("Cheater")), GameRoom::JoinResult::RoomFull);
    QVERIFY(room.isFull());
}

void tst_roomlogic::helloFlowSendsLobbyWelcomeLevel()
{
    GameRoom room;
    room.setLevelsDir(levelsDir());
    QSignalSpy spy(&room, &GameRoom::outgoing);
    QVERIFY(spy.isValid());

    QCOMPARE(room.join(QStringLiteral("Anna")), GameRoom::JoinResult::JoinedTeacher);
    room.handleMessage(Role::Teacher, helloMessage(QStringLiteral("Anna")));
    // Пока один игрок: рассылается lobby
    QVERIFY(hasMessage(spy, Role::Teacher, QStringLiteral("lobby")));

    QCOMPARE(room.join(QStringLiteral("Boris")), GameRoom::JoinResult::JoinedStudent);
    room.handleMessage(Role::Student, helloMessage(QStringLiteral("Boris")));

    // Оба на месте: welcome каждому со своей ролью и запуск уровня 0
    QVERIFY(hasMessage(spy, Role::Teacher, QStringLiteral("welcome")));
    QVERIFY(hasMessage(spy, Role::Student, QStringLiteral("welcome")));
    QVERIFY(hasMessage(spy, Role::Teacher, QStringLiteral("level")));
    QVERIFY(hasMessage(spy, Role::Student, QStringLiteral("level")));
    QCOMPARE(room.phase(), GameRoom::Phase::Playing);

    // Проверим содержимое welcome и level, отправленных учителю
    for (const QList<QVariant>& call : spy) {
        if (call.at(0).value<Role>() != Role::Teacher)
            continue;
        const QJsonObject message = call.at(1).value<QJsonObject>();
        if (message.value(QStringLiteral("type")).toString() == QStringLiteral("welcome")) {
            QCOMPARE(message.value(QStringLiteral("role")).toString(),
                     QStringLiteral("teacher"));
        } else if (message.value(QStringLiteral("type")).toString()
                   == QStringLiteral("level")) {
            QCOMPARE(message.value(QStringLiteral("index")).toInt(), 0);
            QVERIFY(message.value(QStringLiteral("rows")).toArray().size() >= 12);
        }
    }
}

void tst_roomlogic::unknownAndEarlyMessagesIgnored()
{
    GameRoom room;
    room.setLevelsDir(levelsDir());
    QSignalSpy spy(&room, &GameRoom::outgoing);
    QVERIFY(spy.isValid());

    // Ввод до hello и до старта игры игнорируется без падений
    room.handleMessage(Role::Teacher, inputMessage(true, false, false));
    QCOMPARE(room.phase(), GameRoom::Phase::Lobby);

    // Неизвестный тип игнорируется
    room.handleMessage(Role::Teacher,
                       QJsonObject{ { QStringLiteral("type"), QStringLiteral("zzz") } });
    room.tick(); // тик без уровня ничего не делает

    QVERIFY(!hasMessage(spy, Role::Teacher, QStringLiteral("welcome")));
    QVERIFY(!hasMessage(spy, Role::Teacher, QStringLiteral("level")));
    QCOMPARE(room.phase(), GameRoom::Phase::Lobby);
}

void tst_roomlogic::restartReloadsLevel()
{
    GameRoom room;
    room.setLevelsDir(levelsDir());
    QSignalSpy spy(&room, &GameRoom::outgoing);

    QCOMPARE(room.join(QStringLiteral("Anna")), GameRoom::JoinResult::JoinedTeacher);
    QCOMPARE(room.join(QStringLiteral("Boris")), GameRoom::JoinResult::JoinedStudent);
    room.handleMessage(Role::Teacher, helloMessage(QStringLiteral("Anna")));
    room.handleMessage(Role::Student, helloMessage(QStringLiteral("Boris")));
    QVERIFY(room.phase() == GameRoom::Phase::Playing);

    const int levelsBefore = countMessages(spy, Role::Teacher, QStringLiteral("level"));
    room.handleMessage(Role::Teacher, QJsonObject{ { QStringLiteral("type"),
                                                    QStringLiteral("restart") } });
    const int levelsAfter = countMessages(spy, Role::Teacher, QStringLiteral("level"));
    QCOMPARE(levelsAfter, levelsBefore + 1); // уровень перезагружен и разослан заново
    QVERIFY(room.phase() == GameRoom::Phase::Playing);
    QCOMPARE(room.levelIndex(), 0);
}

QTEST_MAIN(tst_roomlogic)
#include "tst_roomlogic.moc"
