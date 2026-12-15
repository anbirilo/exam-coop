#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QList>

#include "types.h"

// Сетевой протокол: JSON, одно сообщение на строку (разделитель '\n').
// Здесь собраны чистые функции разбора и сериализации без сокетов,
// чтобы их можно было тестировать отдельно.

// Типы сообщений сервер -> клиент
enum class ServerMessageType {
    Unknown,        // битый JSON или неизвестный type — игнорируется
    Welcome,        // назначенная роль
    Lobby,          // ожидание второго игрока
    Level,          // строки уровня целиком
    State,          // состояние мира на текущем тике
    LevelComplete,  // уровень пройден
    GameOver        // сессия завершена / игрок отключился
};

// Снимок состояния мира для отрисовки на клиенте
struct ClientSnapshot {
    qint64 tick = 0;
    PlayerState teacher;
    PlayerState student;
    bool gateOpen = false;
    QList<QPair<int, int>> collected; // собранные зачётки (колонка, строка)
    int score = 0;
};

// Результат разбора одного сообщения сервера
struct ServerMessage {
    ServerMessageType type = ServerMessageType::Unknown;
    Role role = Role::Teacher;        // welcome
    int players = 0;                  // lobby
    int index = 0;                    // level / levelComplete
    QStringList rows;                 // level
    ClientSnapshot snapshot;          // state
    QString reason;                   // gameOver
};

// Разбирает строку (без '\n') в типизированное сообщение.
// Битый JSON и неизвестные type дают Unknown и не приводят к падению.
ServerMessage parseServerMessage(const QByteArray& line);

// Сериализация сообщений клиент -> сервер
QJsonObject makeHelloMessage(const QString& name);
QJsonObject makeInputMessage(const InputState& input);
QJsonObject makeRestartMessage();

#endif // CLIENT_PROTOCOL_H
