#include <QApplication>

#include "mainwindow.h"

int main(int argc, char* argv[])
{
    // Клиент — GUI-приложение на Qt Widgets
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    return app.exec();
}
