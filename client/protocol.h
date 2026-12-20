#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QList>

#include "types.h"

enum class ServerMessageType {
    Unknown,
    Welcome,
    Lobby,
    Level,
    State,
    LevelComplete,
    GameOver
};

struct ClientSnapshot {
    qint64 tick = 0;
    PlayerState teacher;
    PlayerState student;
    bool gateOpen = false;
    QList<QPair<int, int>> collected;
    int score = 0;
};

struct ServerMessage {
    ServerMessageType type = ServerMessageType::Unknown;
    Role role = Role::Teacher;
    int players = 0;
    int index = 0;
    QStringList rows;
    ClientSnapshot snapshot;
    QString reason;
};

ServerMessage parseServerMessage(const QByteArray& line);

QJsonObject makeHelloMessage(const QString& name);
QJsonObject makeInputMessage(const InputState& input);
QJsonObject makeRestartMessage();

#endif
