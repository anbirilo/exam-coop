#include <QCoreApplication>

#include "env.h"
#include "gamecore.h"
#include "gameserver.h"
#include "logging.h"

int main(int argc, char* argv[])
{
    // Сервер работает без GUI: достаточно QCoreApplication
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("exam_server"));

    // Порт берём из переменной окружения GAME_SERVER_PORT (по умолчанию 45454)
    const quint16 port = static_cast<quint16>(
        envOr("GAME_SERVER_PORT", QStringLiteral("45454")).toInt());

    GameServer server;
    if (!server.start(port)) {
        serverlog::write(QStringLiteral("failed to start server on port ")
                         + QString::number(port));
        return 1;
    }

    serverlog::write(QStringLiteral("exam_server ready, gamecore version ")
                     + QString::number(gamecoreVersion()));
    return app.exec();
}
