#include <QApplication>
#include <QMainWindow>

#include "env.h"

int main(int argc, char* argv[])
{
    // Клиент — GUI-приложение на Qt Widgets
    QApplication app(argc, argv);

    // Адрес сервера берётся только из окружения (сетевой контракт), в UI не вводится
    const QString host = envOr("GAME_SERVER_HOST", QStringLiteral("127.0.0.1"));
    const int port = envOr("GAME_SERVER_PORT", QStringLiteral("45454")).toInt();

    // Пока пустое главное окно; адрес показываем в заголовке для отладки
    QMainWindow window;
    window.setWindowTitle(
        QStringLiteral("Exam Client  (%1:%2)").arg(host).arg(port));
    window.resize(800, 600);
    window.show();

    return app.exec();
}
