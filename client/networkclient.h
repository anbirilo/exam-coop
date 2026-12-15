#ifndef CLIENT_NETWORKCLIENT_H
#define CLIENT_NETWORKCLIENT_H

#include <QAbstractSocket>
#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QTimer>

#include "protocol.h"
#include "types.h"

// Сетевой слой клиента БЕЗ GUI: подключение к серверу, буферизация входящих
// данных, разбор сообщений (чистые функции из protocol.h) и рассылка
// типизированных сигналов для интерфейса.
class NetworkClient : public QObject {
    Q_OBJECT

public:
    explicit NetworkClient(QObject* parent = nullptr);
    ~NetworkClient() override;

    // Читает GAME_SERVER_HOST и GAME_SERVER_PORT через envOr и подключается
    void connectToServer(const QString& name);

    // Явные адрес и порт (для тестов и особых случаев)
    void connectToHost(const QString& host, quint16 port, const QString& name);

    // Отправляет input ТОЛЬКО при изменении состояния ввода (не на каждый кадр)
    void sendInput(const InputState& input);

    void sendRestart();

    void disconnectFromServer();

    bool isConnected() const;
    QString serverHost() const;
    quint16 serverPort() const;

signals:
    void welcomeReceived(Role role);
    void lobbyUpdated(int players);
    void levelReceived(int index, const QStringList& rows);
    void stateReceived(const ClientSnapshot& snapshot);
    void levelCompleted(int index);
    void gameOver(const QString& reason);
    void connectionError(const QString& text);
    void disconnected();

private slots:
    void onConnected();
    void onReadyRead();
    void onSocketError(QAbstractSocket::SocketError error);
    void onConnectTimeout();

private:
    void handleLine(const QByteArray& line);
    void sendJson(const QJsonObject& message);
    void failConnection(const QString& text);

    QTcpSocket* m_socket = nullptr;
    QTimer* m_connectTimeout = nullptr; // 5 секунд на подключение

    QByteArray m_buffer;
    QString m_name;
    QString m_host;
    quint16 m_port = 0;
    bool m_connecting = false;          // ждём установления соединения
    InputState m_lastSentInput;         // для дедупликации input
};

#endif // CLIENT_NETWORKCLIENT_H
