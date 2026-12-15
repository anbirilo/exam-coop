#include "networkclient.h"

#include <QJsonDocument>

#include "env.h"

namespace {
// Время на установление соединения (по контракту — 5 секунд)
constexpr int kConnectTimeoutMs = 5000;
} // namespace

NetworkClient::NetworkClient(QObject* parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_connectTimeout(new QTimer(this))
{
    m_connectTimeout->setSingleShot(true);
    m_connectTimeout->setInterval(kConnectTimeoutMs);

    connect(m_socket, &QTcpSocket::connected, this, &NetworkClient::onConnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &NetworkClient::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, [this] {
        m_connecting = false;
        m_connectTimeout->stop();
        m_buffer.clear();
        emit disconnected();
    });
    connect(m_socket, &QTcpSocket::errorOccurred, this, &NetworkClient::onSocketError);
    connect(m_connectTimeout, &QTimer::timeout, this, &NetworkClient::onConnectTimeout);
}

NetworkClient::~NetworkClient() = default;

void NetworkClient::connectToServer(const QString& name)
{
    // Адрес сервера берём из окружения (сетевой контракт), в UI он не вводится
    const QString host = envOr("GAME_SERVER_HOST", QStringLiteral("127.0.0.1"));
    const quint16 port = static_cast<quint16>(
        envOr("GAME_SERVER_PORT", QStringLiteral("45454")).toInt());
    connectToHost(host, port, name);
}

void NetworkClient::connectToHost(const QString& host, quint16 port, const QString& name)
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->abort();

    m_name = name;
    m_host = host;
    m_port = port;
    m_buffer.clear();
    m_lastSentInput = InputState{};
    m_connecting = true;
    m_connectTimeout->start();
    m_socket->connectToHost(host, port);
}

void NetworkClient::sendInput(const InputState& input)
{
    // Отправляем только при изменении состояния ввода
    if (m_lastSentInput.left == input.left && m_lastSentInput.right == input.right
        && m_lastSentInput.jump == input.jump) {
        return;
    }
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_lastSentInput = input;
    sendJson(makeInputMessage(input));
}

void NetworkClient::sendRestart()
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    sendJson(makeRestartMessage());
}

void NetworkClient::disconnectFromServer()
{
    m_connecting = false;
    m_connectTimeout->stop();
    m_socket->disconnectFromHost();
}

bool NetworkClient::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

QString NetworkClient::serverHost() const
{
    return m_host;
}

quint16 NetworkClient::serverPort() const
{
    return m_port;
}

void NetworkClient::onConnected()
{
    m_connecting = false;
    m_connectTimeout->stop();
    // Сразу представляемся: сервер назначит роль по порядку подключения
    sendJson(makeHelloMessage(m_name));
}

void NetworkClient::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

    // Одно сообщение на строку, разделитель '\n'
    int newline = 0;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(newline);
        m_buffer.remove(0, newline + 1);
        handleLine(line);
    }
}

void NetworkClient::handleLine(const QByteArray& line)
{
    const ServerMessage message = parseServerMessage(line);
    switch (message.type) {
    case ServerMessageType::Welcome:
        emit welcomeReceived(message.role);
        break;
    case ServerMessageType::Lobby:
        emit lobbyUpdated(message.players);
        break;
    case ServerMessageType::Level:
        emit levelReceived(message.index, message.rows);
        break;
    case ServerMessageType::State:
        emit stateReceived(message.snapshot);
        break;
    case ServerMessageType::LevelComplete:
        emit levelCompleted(message.index);
        break;
    case ServerMessageType::GameOver:
        emit gameOver(message.reason);
        break;
    case ServerMessageType::Unknown:
        // Битый JSON или неизвестный тип игнорируем без падения
        break;
    }
}

void NetworkClient::onSocketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error);
    // Ошибки фазы подключения сообщаем понятным текстом
    if (!m_connecting)
        return;
    failConnection(QStringLiteral("Не удалось подключиться к %1:%2")
                       .arg(m_host)
                       .arg(m_port));
}

void NetworkClient::onConnectTimeout()
{
    if (!m_connecting)
        return;
    failConnection(QStringLiteral("Не удалось подключиться к %1:%2 (таймаут 5 секунд)")
                       .arg(m_host)
                       .arg(m_port));
}

void NetworkClient::failConnection(const QString& text)
{
    m_connecting = false;
    m_connectTimeout->stop();
    m_socket->abort();
    emit connectionError(text);
}

void NetworkClient::sendJson(const QJsonObject& message)
{
    const QByteArray data = QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
    m_socket->write(data);
    m_socket->flush();
}
