#ifndef SERVER_GAMESERVER_H
#define SERVER_GAMESERVER_H

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include "gameroom.h"

class GameServer : public QObject {
    Q_OBJECT

public:
    explicit GameServer(QObject* parent = nullptr);

    bool start(quint16 port);

private slots:
    void onNewConnection();
    void onTick();
    void onNextLevelTimeout();
    void onRoomOutgoing(Role target, const QJsonObject& message);
    void onGameStarted();
    void onSessionFinished();

private:
    void onReadyRead(QTcpSocket* socket);
    void onSocketDisconnected(QTcpSocket* socket);
    void processLine(QTcpSocket* socket, const QByteArray& line);
    void sendJson(QTcpSocket* socket, const QJsonObject& message);
    void stopTimers();

    QTcpServer* m_server = nullptr;
    GameRoom* m_room = nullptr;
    QTimer* m_tickTimer = nullptr;
    QTimer* m_nextLevelTimer = nullptr;

    QHash<QTcpSocket*, Role> m_roles;

    QHash<QTcpSocket*, QByteArray> m_buffers;
};

#endif
