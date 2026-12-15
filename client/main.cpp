#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QStandardPaths>

#include <cstdio>

#include "mainwindow.h"

namespace {

// У GUI-клиента нет консоли: без обработчика предупреждения Qt на Windows
// уходят в OutputDebugString и их не видно. Дублируем их в файл рядом с
// данными приложения (и в stderr при запуске из терминала).
void fileMessageHandler(QtMsgType type, const QMessageLogContext& context,
                        const QString& message)
{
    Q_UNUSED(type);
    Q_UNUSED(context);
    static QFile logFile([] {
        const QString dir =
            QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        QDir().mkpath(dir);
        return dir + QStringLiteral("/exam_client.log");
    }());
    if (!logFile.isOpen())
        logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);

    const QString line = QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz "))
                         + message + QLatin1Char('\n');
    if (logFile.isOpen()) {
        logFile.write(line.toUtf8());
        logFile.flush();
    }
    std::fputs(qPrintable(line), stderr);
    std::fflush(stderr);
}

} // namespace

int main(int argc, char* argv[])
{
    // Клиент — GUI-приложение на Qt Widgets
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("exam_client"));
    QCoreApplication::setOrganizationName(QStringLiteral("ExamCoop"));
    qInstallMessageHandler(fileMessageHandler);

    MainWindow window;
    window.show();

    return app.exec();
}
