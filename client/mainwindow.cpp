#include "mainwindow.h"

#include <QFont>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QVBoxLayout>

#include "env.h"

namespace {
// Названия уровней сессии
QStringList levelNames()
{
    return { QStringLiteral("Матан"),
             QStringLiteral("Линал"),
             QStringLiteral("Программирование") };
}
} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_client(new NetworkClient(this))
{
    buildUi();

    connect(m_client, &NetworkClient::lobbyUpdated, this, [this](int players) {
        m_waitingLabel->setText(
            QStringLiteral("Ждём второго игрока (%1/2)...").arg(players));
    });

    connect(m_client, &NetworkClient::welcomeReceived, this, [this](Role role) {
        m_myRole = role;
        m_hudRoleLabel->setText(role == Role::Teacher
                                    ? QStringLiteral("Роль: Преподаватель")
                                    : QStringLiteral("Роль: Студент"));
    });

    connect(m_client, &NetworkClient::levelReceived, this,
            [this](int index, const QStringList& rows) {
                m_gameView->buildLevel(index, rows);
                m_hudLevelLabel->setText(levelName(index));
                m_levelDoneLabel->hide();
                showScreen(ScreenGame);
                m_gameView->setFocus();
            });

    // Перерисовка только по данным от сервера, без таймера
    connect(m_client, &NetworkClient::stateReceived, this, [this](const ClientSnapshot& snapshot) {
        m_gameView->updateState(snapshot);
        m_hudScoreLabel->setText(QStringLiteral("Зачётки: %1").arg(snapshot.score));
    });

    connect(m_client, &NetworkClient::levelCompleted, this, [this](int index) {
        Q_UNUSED(index);
        m_levelDoneLabel->setText(QStringLiteral("Уровень пройден!"));
        m_levelDoneLabel->show();
    });

    connect(m_client, &NetworkClient::gameOver, this, [this](const QString& reason) {
        m_gameView->clearInput();
        m_resultLabel->setText(reason == QStringLiteral("session passed")
                                   ? QStringLiteral("Сессия сдана!")
                                   : QStringLiteral("Игра завершена: %1").arg(reason));
        showScreen(ScreenResult);
    });

    connect(m_client, &NetworkClient::connectionError, this, [this](const QString& text) {
        m_gameView->clearInput();
        QMessageBox::critical(this, QStringLiteral("Ошибка соединения"), text);
        showScreen(ScreenMenu);
    });

    connect(m_client, &NetworkClient::disconnected, this, [this] {
        // Осознанный уход в меню не сопровождаем сообщением об ошибке
        if (m_leaving || m_stack->currentIndex() == ScreenMenu)
            return;
        m_gameView->clearInput();
        QMessageBox::information(this, QStringLiteral("Соединение потеряно"),
                                 QStringLiteral("Сервер отключился."));
        showScreen(ScreenMenu);
    });

    showScreen(ScreenMenu);
}

void MainWindow::buildUi()
{
    m_stack = new QStackedWidget(this);
    m_stack->addWidget(createMenuScreen());
    m_stack->addWidget(createWaitingScreen());
    m_stack->addWidget(createGameScreen());
    m_stack->addWidget(createResultScreen());
    setCentralWidget(m_stack);
    setWindowTitle(QStringLiteral("Сессия вдвоём — exam_client"));
    resize(960, 640);
    updateFonts();
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    updateFonts();
}

void MainWindow::updateFonts()
{
    // Масштаб интерфейса пропорционален высоте окна (640 — базовая высота),
    // чтобы на весь экран шрифты и кнопки оставались читаемыми
    const qreal scale = qBound<qreal>(1.0, height() / 640.0, 2.6);
    auto scaledFont = [](qreal basePointSize, qreal factor) {
        QFont font;
        font.setPointSizeF(qMax<qreal>(6.0, basePointSize * factor));
        return font;
    };

    if (m_titleLabel)
        m_titleLabel->setFont(scaledFont(20, scale));
    if (m_waitingLabel)
        m_waitingLabel->setFont(scaledFont(14, scale));
    if (m_resultLabel)
        m_resultLabel->setFont(scaledFont(18, scale));
    if (m_serverInfoLabel)
        m_serverInfoLabel->setFont(scaledFont(8, scale));

    if (m_hudLevelLabel) {
        QFont font = m_hudLevelLabel->font();
        font.setPointSizeF(qMax<qreal>(6.0, 10.0 * scale));
        font.setBold(true);
        m_hudLevelLabel->setFont(font);
    }
    for (QLabel* label : { m_hudScoreLabel, m_hudRoleLabel }) {
        if (label)
            label->setFont(scaledFont(10, scale));
    }
    if (m_levelDoneLabel)
        m_levelDoneLabel->setFont(scaledFont(10, scale));

    const int nameWidth = static_cast<int>(260 * scale);
    if (m_nameEdit)
        m_nameEdit->setFixedWidth(nameWidth);
    if (m_connectButton)
        m_connectButton->setFixedWidth(nameWidth);
    if (m_menuButton)
        m_menuButton->setFixedWidth(static_cast<int>(200 * scale));
}

QWidget* MainWindow::createMenuScreen()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignHCenter);

    auto* title = new QLabel(QStringLiteral("Сессия вдвоём"), page);
    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);
    m_titleLabel = title;

    m_nameEdit = new QLineEdit(page);
    m_nameEdit->setPlaceholderText(QStringLiteral("Ваше имя"));
    m_nameEdit->setFixedWidth(260);
    m_nameEdit->setText(QStringLiteral("Игрок"));

    m_connectButton = new QPushButton(QStringLiteral("Подключиться"), page);
    m_connectButton->setFixedWidth(260);

    // Адрес сервера в UI не вводится: берём из переменных окружения и показываем
    // мелким текстом для отладки
    const QString host = envOr("GAME_SERVER_HOST", QStringLiteral("127.0.0.1"));
    const QString port = envOr("GAME_SERVER_PORT", QStringLiteral("45454"));
    m_serverInfoLabel = new QLabel(
        QStringLiteral("Сервер: %1:%2 (из переменных окружения GAME_SERVER_HOST/PORT)")
            .arg(host, port),
        page);
    QFont smallFont = m_serverInfoLabel->font();
    smallFont.setPointSize(8);
    m_serverInfoLabel->setFont(smallFont);
    m_serverInfoLabel->setStyleSheet(QStringLiteral("color: #888;"));

    layout->addStretch();
    layout->addWidget(title, 0, Qt::AlignHCenter);
    layout->addWidget(m_nameEdit, 0, Qt::AlignHCenter);
    layout->addWidget(m_connectButton, 0, Qt::AlignHCenter);
    layout->addWidget(m_serverInfoLabel, 0, Qt::AlignHCenter);
    layout->addStretch();

    connect(m_connectButton, &QPushButton::clicked, this, [this] {
        QString name = m_nameEdit->text().trimmed();
        if (name.isEmpty())
            name = QStringLiteral("Игрок");
        m_leaving = false;
        m_client->connectToServer(name);
        m_waitingLabel->setText(QStringLiteral("Ждём второго игрока (1/2)..."));
        showScreen(ScreenWaiting);
    });

    return page;
}

QWidget* MainWindow::createWaitingScreen()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignHCenter);

    m_waitingLabel = new QLabel(QStringLiteral("Ждём второго игрока (1/2)..."), page);
    QFont font = m_waitingLabel->font();
    font.setPointSize(14);
    m_waitingLabel->setFont(font);

    auto* hint = new QLabel(QStringLiteral("Запустите второй экземпляр клиента"), page);
    hint->setStyleSheet(QStringLiteral("color: #888;"));

    layout->addStretch();
    layout->addWidget(m_waitingLabel, 0, Qt::AlignHCenter);
    layout->addWidget(hint, 0, Qt::AlignHCenter);
    layout->addStretch();
    return page;
}

QWidget* MainWindow::createGameScreen()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(2);

    // HUD: название уровня, счёт зачёток, роль игрока, сообщение о прохождении
    auto* hud = new QHBoxLayout();
    m_hudLevelLabel = new QLabel(page);
    QFont hudFont = m_hudLevelLabel->font();
    hudFont.setBold(true);
    m_hudLevelLabel->setFont(hudFont);
    m_hudScoreLabel = new QLabel(QStringLiteral("Зачётки: 0"), page);
    m_hudRoleLabel = new QLabel(page);
    m_levelDoneLabel = new QLabel(page);
    m_levelDoneLabel->setStyleSheet(QStringLiteral("color: #2e9e4f; font-weight: bold;"));
    m_levelDoneLabel->hide();
    hud->addWidget(m_hudLevelLabel);
    hud->addWidget(m_hudScoreLabel);
    hud->addWidget(m_hudRoleLabel);
    hud->addStretch();
    hud->addWidget(m_levelDoneLabel);
    layout->addLayout(hud);

    m_gameView = new GameView(m_client, page);
    layout->addWidget(m_gameView, 1);
    return page;
}

QWidget* MainWindow::createResultScreen()
{
    auto* page = new QWidget(this);
    auto* layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignHCenter);

    m_resultLabel = new QLabel(page);
    QFont font = m_resultLabel->font();
    font.setPointSize(18);
    font.setBold(true);
    m_resultLabel->setFont(font);
    m_resultLabel->setAlignment(Qt::AlignHCenter);

    auto* menuButton = new QPushButton(QStringLiteral("В меню"), page);
    menuButton->setFixedWidth(200);
    m_menuButton = menuButton;
    connect(menuButton, &QPushButton::clicked, this, [this] {
        m_leaving = true;
        m_client->disconnectFromServer();
        showScreen(ScreenMenu);
    });

    layout->addStretch();
    layout->addWidget(m_resultLabel);
    layout->addWidget(menuButton, 0, Qt::AlignHCenter);
    layout->addStretch();
    return page;
}

void MainWindow::showScreen(Screen screen)
{
    m_stack->setCurrentIndex(screen);
    if (screen == ScreenGame && m_gameView)
        m_gameView->setFocus();
}

QString MainWindow::levelName(int index)
{
    const QStringList names = levelNames();
    if (index >= 0 && index < names.size())
        return names.at(index);
    return QStringLiteral("Уровень %1").arg(index + 1);
}
