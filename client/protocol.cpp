#include "protocol.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

ServerMessage parseServerMessage(const QByteArray& line)
{
    ServerMessage result;

    // Битый JSON: возвращаем Unknown, не падаем
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return result;

    const QJsonObject object = document.object();
    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("welcome")) {
        result.type = ServerMessageType::Welcome;
        result.role = (object.value(QStringLiteral("role")).toString()
                       == QStringLiteral("student"))
                          ? Role::Student
                          : Role::Teacher;
    } else if (type == QStringLiteral("lobby")) {
        result.type = ServerMessageType::Lobby;
        result.players = object.value(QStringLiteral("players")).toInt();
    } else if (type == QStringLiteral("level")) {
        result.type = ServerMessageType::Level;
        result.index = object.value(QStringLiteral("index")).toInt();
        const QJsonArray rows = object.value(QStringLiteral("rows")).toArray();
        for (const QJsonValue& value : rows)
            result.rows.append(value.toString());
    } else if (type == QStringLiteral("state")) {
        result.type = ServerMessageType::State;
        ClientSnapshot& snapshot = result.snapshot;
        snapshot.tick = static_cast<qint64>(object.value(QStringLiteral("tick")).toInteger());

        const QJsonArray players = object.value(QStringLiteral("players")).toArray();
        for (const QJsonValue& value : players) {
            const QJsonObject player = value.toObject();
            PlayerState state;
            const bool isTeacher =
                player.value(QStringLiteral("role")).toString() == QStringLiteral("teacher");
            state.role = isTeacher ? Role::Teacher : Role::Student;
            state.x = player.value(QStringLiteral("x")).toDouble();
            state.y = player.value(QStringLiteral("y")).toDouble();
            state.alive = player.value(QStringLiteral("alive")).toBool();
            state.atExit = player.value(QStringLiteral("atExit")).toBool();
            if (isTeacher)
                snapshot.teacher = state;
            else
                snapshot.student = state;
        }

        snapshot.gateOpen = object.value(QStringLiteral("gateOpen")).toBool();
        const QJsonArray collected = object.value(QStringLiteral("collected")).toArray();
        for (const QJsonValue& value : collected) {
            const QJsonArray pair = value.toArray();
            if (pair.size() == 2)
                snapshot.collected.append(qMakePair(pair.at(0).toInt(), pair.at(1).toInt()));
        }
        snapshot.score = object.value(QStringLiteral("score")).toInt();
    } else if (type == QStringLiteral("levelComplete")) {
        result.type = ServerMessageType::LevelComplete;
        result.index = object.value(QStringLiteral("index")).toInt();
    } else if (type == QStringLiteral("gameOver")) {
        result.type = ServerMessageType::GameOver;
        result.reason = object.value(QStringLiteral("reason")).toString();
    }

    // Неизвестный type остаётся Unknown — вызывающий его игнорирует
    return result;
}

QJsonObject makeHelloMessage(const QString& name)
{
    QJsonObject message;
    message[QStringLiteral("type")] = QStringLiteral("hello");
    message[QStringLiteral("name")] = name;
    return message;
}

QJsonObject makeInputMessage(const InputState& input)
{
    QJsonObject message;
    message[QStringLiteral("type")] = QStringLiteral("input");
    message[QStringLiteral("left")] = input.left;
    message[QStringLiteral("right")] = input.right;
    message[QStringLiteral("jump")] = input.jump;
    return message;
}

QJsonObject makeRestartMessage()
{
    QJsonObject message;
    message[QStringLiteral("type")] = QStringLiteral("restart");
    return message;
}
