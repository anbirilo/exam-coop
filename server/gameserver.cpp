#include "gameserver.h"

#include <QCoreApplication>
#include <QDir>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QNetworkInterface>

#include "env.h"
#include "logging.h"

GameServer::GameServer(QObject* parent)
    : QObject(parent)
    , m_server(new QTcpServer(this))
    , m_room(new GameRoom(this))
    , m_tickTimer(new QTimer(this))
    , m_nextLevelTimer(new QTimer(this))
{
    m_tickTimer->setInterval(33);
    m_tickTimer->setTimerType(Qt::PreciseTimer);
    m_nextLevelTimer->setSingleShot(true);
    m_nextLevelTimer->setInterval(2000);

    connect(m_server, &QTcpServer::newConnection, this, &GameServer::onNewConnection);
    connect(m_tickTimer, &QTimer::timeout, this, &GameServer::onTick);
    connect(m_nextLevelTimer, &QTimer::timeout, this, &GameServer::onNextLevelTimeout);

    connect(m_room, &GameRoom::outgoing, this, &GameServer::onRoomOutgoing);
    connect(m_room, &GameRoom::gameStarted, this, &GameServer::onGameStarted);
    connect(m_room, &GameRoom::levelCompleted, this, [this](int) {
        m_nextLevelTimer->start();
    });

    connect(m_room, &GameRoom::restartRequested, this, [this] {
        m_nextLevelTimer->stop();
    });
    connect(m_room, &GameRoom::sessionFinished, this, &GameServer::onSessionFinished);
}

bool GameServer::start(quint16 port)
{

    m_room->setLevelsDir(
        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("levels")));

    if (!m_server->listen(QHostAddress::Any, port)) {
        serverlog::write(QStringLiteral("listen failed on port %1: %2")
                             .arg(port)
                             .arg(m_server->errorString()));
        return false;
    }
    serverlog::write(QStringLiteral("listening on 0.0.0.0:%1 (levels: %2)")
                         .arg(port)
                         .arg(m_room->levelsDir()));

    const QList<QHostAddress> addresses = QNetworkInterface::allAddresses();
    for (const QHostAddress& address : addresses) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback())
            serverlog::write(QStringLiteral("  клиентам можно указать: %1:%2")
                                 .arg(address.toString())
                                 .arg(port));
    }
    return true;
}

void GameServer::onNewConnection()
{
    while (QTcpSocket* socket = m_server->nextPendingConnection()) {

        if (m_buffers.size() >= 2) {
            QJsonObject message;
            message[QStringLiteral("type")] = QStringLiteral("gameOver");
            message[QStringLiteral("reason")] = QStringLiteral("room full");
            sendJson(socket, message);
            socket->flush();
            socket->disconnectFromHost();
            serverlog::write(QStringLiteral("connection rejected: room full"));
            continue;
        }

        m_buffers.insert(socket, QByteArray());
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { onReadyRead(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] { onSocketDisconnected(socket); });

        connect(socket, &QTcpSocket::disconnected, socket, &QTcpSocket::deleteLater);
        serverlog::write(QStringLiteral("client connected"));
    }
}

void GameServer::onReadyRead(QTcpSocket* socket)
{
    QByteArray& buffer = m_buffers[socket];
    buffer.append(socket->readAll());

    int newline = 0;
    while ((newline = buffer.indexOf('\n')) >= 0) {
        const QByteArray line = buffer.left(newline);
        buffer.remove(0, newline + 1);
        processLine(socket, line);

        if (!m_buffers.contains(socket))
            return;
    }
}

void GameServer::processLine(QTcpSocket* socket, const QByteArray& line)
{
    if (line.trimmed().isEmpty())
        return;

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        serverlog::write(QStringLiteral("broken json ignored: ")
                         + QString::fromUtf8(line.trimmed()));
        return;
    }
    const QJsonObject message = document.object();

    if (message.value(QStringLiteral("type")).toString() == QStringLiteral("hello")) {
        if (m_roles.contains(socket)) {
            serverlog::write(QStringLiteral("duplicate hello ignored"));
            return;
        }
        const QString name = message.value(QStringLiteral("name")).toString();
        const GameRoom::JoinResult result = m_room->join(name);
        if (result == GameRoom::JoinResult::RoomFull) {
            QJsonObject gameOver;
            gameOver[QStringLiteral("type")] = QStringLiteral("gameOver");
            gameOver[QStringLiteral("reason")] = QStringLiteral("room full");
            sendJson(socket, gameOver);
            socket->flush();
            socket->disconnectFromHost();
            serverlog::write(QStringLiteral("hello rejected: room full"));
            return;
        }
        const Role role = (result == GameRoom::JoinResult::JoinedTeacher)
                              ? Role::Teacher
                              : Role::Student;
        m_roles.insert(socket, role);
        m_room->handleMessage(role, message);
        return;
    }

    const auto it = m_roles.constFind(socket);
    if (it == m_roles.constEnd()) {
        serverlog::write(QStringLiteral("message before hello ignored"));
        return;
    }
    m_room->handleMessage(it.value(), message);
}

void GameServer::onTick()
{
    m_room->tick();
}

void GameServer::onNextLevelTimeout()
{
    m_room->advanceLevel();
}

void GameServer::onRoomOutgoing(Role target, const QJsonObject& message)
{
    for (auto it = m_roles.constBegin(); it != m_roles.constEnd(); ++it) {
        if (it.value() == target)
            sendJson(it.key(), message);
    }
}

void GameServer::onGameStarted()
{
    m_tickTimer->start();
}

void GameServer::onSessionFinished()
{
    stopTimers();
}

void GameServer::sendJson(QTcpSocket* socket, const QJsonObject& message)
{
    const QByteArray data = QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
    socket->write(data);
    socket->flush();
}

void GameServer::stopTimers()
{
    m_tickTimer->stop();
    m_nextLevelTimer->stop();
}

void GameServer::onSocketDisconnected(QTcpSocket* socket)
{
    m_buffers.remove(socket);
    const auto it = m_roles.constFind(socket);
    if (it == m_roles.constEnd()) {
        serverlog::write(QStringLiteral("client disconnected (before hello)"));
        return;
    }
    const Role role = it.value();
    m_roles.remove(socket);
    serverlog::write(QStringLiteral("player disconnected"));

    stopTimers();
    m_room->playerLeft(role);
}
