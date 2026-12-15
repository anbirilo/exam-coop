#include <QtTest>

#include <QJsonDocument>

#include "protocol.h"

// Тесты чистых функций протокола (Промпт 6, п.3)
class tst_protocol : public QObject {
    Q_OBJECT

private slots:
    void helloMessageRoundTrip();
    void inputMessageRoundTrip();
    void restartMessageRoundTrip();
    void parseWelcomeMessage();
    void parseStateMessage();
    void parseLevelMessage();
    void brokenJsonDoesNotCrash();
    void unknownTypeIgnored();
};

void tst_protocol::helloMessageRoundTrip()
{
    const QJsonObject obj = makeHelloMessage(QStringLiteral("Anna"));
    const QByteArray bytes = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    const QJsonObject back = QJsonDocument::fromJson(bytes).object();
    QCOMPARE(back.value(QStringLiteral("type")).toString(), QStringLiteral("hello"));
    QCOMPARE(back.value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
}

void tst_protocol::inputMessageRoundTrip()
{
    const InputState input{ true, false, true };
    const QJsonObject obj = makeInputMessage(input);
    const QByteArray bytes = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    const QJsonObject back = QJsonDocument::fromJson(bytes).object();
    QCOMPARE(back.value(QStringLiteral("type")).toString(), QStringLiteral("input"));
    QCOMPARE(back.value(QStringLiteral("left")).toBool(), true);
    QCOMPARE(back.value(QStringLiteral("right")).toBool(), false);
    QCOMPARE(back.value(QStringLiteral("jump")).toBool(), true);
}

void tst_protocol::restartMessageRoundTrip()
{
    const QByteArray bytes =
        QJsonDocument(makeRestartMessage()).toJson(QJsonDocument::Compact);
    const QJsonObject back = QJsonDocument::fromJson(bytes).object();
    QCOMPARE(back.value(QStringLiteral("type")).toString(), QStringLiteral("restart"));
}

void tst_protocol::parseWelcomeMessage()
{
    const ServerMessage message =
        parseServerMessage(QByteArray("{\"type\":\"welcome\",\"role\":\"student\"}"));
    QVERIFY(message.type == ServerMessageType::Welcome);
    QVERIFY(message.role == Role::Student);
}

void tst_protocol::parseStateMessage()
{
    const ServerMessage message = parseServerMessage(QByteArray(
        "{\"type\":\"state\",\"tick\":42,"
        "\"players\":[{\"role\":\"teacher\",\"x\":5.5,\"y\":6.1,\"alive\":true,\"atExit\":false},"
        "{\"role\":\"student\",\"x\":13.1,\"y\":9.1,\"alive\":false,\"atExit\":true}],"
        "\"gateOpen\":true,\"collected\":[[3,4],[7,8]],\"score\":2}"));
    QVERIFY(message.type == ServerMessageType::State);
    QCOMPARE(message.snapshot.tick, qint64(42));
    QVERIFY(message.snapshot.teacher.role == Role::Teacher);
    QCOMPARE(message.snapshot.teacher.x, 5.5);
    QVERIFY(message.snapshot.teacher.alive);
    QVERIFY(message.snapshot.student.role == Role::Student);
    QCOMPARE(message.snapshot.student.x, 13.1);
    QVERIFY(!message.snapshot.student.alive);
    QVERIFY(message.snapshot.student.atExit);
    QVERIFY(message.snapshot.gateOpen);
    QCOMPARE(message.snapshot.collected.size(), 2);
    QVERIFY(message.snapshot.collected.first() == qMakePair(3, 4));
    QCOMPARE(message.snapshot.score, 2);
}

void tst_protocol::parseLevelMessage()
{
    const ServerMessage message = parseServerMessage(QByteArray(
        "{\"type\":\"level\",\"index\":2,\"rows\":[\"#####\",\"#t.s#\",\"#####\"]}"));
    QVERIFY(message.type == ServerMessageType::Level);
    QCOMPARE(message.index, 2);
    QCOMPARE(message.rows.size(), 3);
    QCOMPARE(message.rows.at(1), QStringLiteral("#t.s#"));
}

void tst_protocol::brokenJsonDoesNotCrash()
{
    QVERIFY(parseServerMessage(QByteArray("this is not json")).type
            == ServerMessageType::Unknown);
    QVERIFY(parseServerMessage(QByteArray()).type == ServerMessageType::Unknown);
    QVERIFY(parseServerMessage(QByteArray("[1,2,3]")).type == ServerMessageType::Unknown);
}

void tst_protocol::unknownTypeIgnored()
{
    QVERIFY(parseServerMessage(QByteArray("{\"type\":\"totally_new\"}")).type
            == ServerMessageType::Unknown);
    QVERIFY(parseServerMessage(QByteArray("{}")).type == ServerMessageType::Unknown);
}

QTEST_MAIN(tst_protocol)
#include "tst_protocol.moc"
