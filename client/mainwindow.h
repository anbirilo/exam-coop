#ifndef CLIENT_MAINWINDOW_H
#define CLIENT_MAINWINDOW_H

#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>

#include "gameview.h"
#include "networkclient.h"
#include "types.h"

// Главное окно клиента: четыре экрана (меню, ожидание, игра, итог),
// все данные игры приходят от сервера через NetworkClient.
// Шрифты и размеры элементов масштабируются под высоту окна,
// поэтому на весь экран интерфейс остаётся читаемым.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    // Экраны QStackedWidget
    enum Screen { ScreenMenu = 0, ScreenWaiting = 1, ScreenGame = 2, ScreenResult = 3 };

    void buildUi();
    QWidget* createMenuScreen();
    QWidget* createWaitingScreen();
    QWidget* createGameScreen();
    QWidget* createResultScreen();
    void showScreen(Screen screen);
    void updateFonts();
    static QString levelName(int index);

    NetworkClient* m_client = nullptr;
    QStackedWidget* m_stack = nullptr;
    GameView* m_gameView = nullptr;

    QLabel* m_titleLabel = nullptr;
    QLineEdit* m_nameEdit = nullptr;
    QPushButton* m_connectButton = nullptr;
    QLabel* m_serverInfoLabel = nullptr;
    QLabel* m_waitingLabel = nullptr;
    QLabel* m_hudLevelLabel = nullptr;
    QLabel* m_hudScoreLabel = nullptr;
    QLabel* m_hudRoleLabel = nullptr;
    QLabel* m_levelDoneLabel = nullptr;
    QLabel* m_resultLabel = nullptr;
    QPushButton* m_menuButton = nullptr;

    Role m_myRole = Role::Teacher;
    bool m_leaving = false; // осознанный уход в меню: без сообщений о потере связи
};

#endif // CLIENT_MAINWINDOW_H
