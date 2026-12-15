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

// Сетевой слой сервера: приём подключений (максимум 2 клиента), буферизация
// входящих данных с делением по '\n', разбор JSON, доставка сообщений комнаты
// по ролям и все таймеры (тики 30 Гц, пауза 2 секунды между уровнями).
class GameServer : public QObject {
    Q_OBJECT

public:
    explicit GameServer(QObject* parent = nullptr);

    // Слушает QHostAddress::Any на заданном порту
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
    QTimer* m_tickTimer = nullptr;       // шаг физики каждые 33 мс
    QTimer* m_nextLevelTimer = nullptr;  // пауза 2 секунды после levelComplete

    // Роли клиентов, прошедших hello (сокет -> роль)
    QHash<QTcpSocket*, Role> m_roles;
    // Буфер приёма на каждое подключение, включая ещё не поздоровавшие
    QHash<QTcpSocket*, QByteArray> m_buffers;
};

#endif // SERVER_GAMESERVER_H
