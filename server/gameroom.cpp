#include "gameroom.h"

#include <QDir>
#include <QJsonArray>

#include "logging.h"

GameRoom::GameRoom(QObject* parent)
    : QObject(parent)
{
}

GameRoom::JoinResult GameRoom::join(const QString& name)
{
    // Роли назначаются строго по порядку подключения
    if (!m_teacherJoined) {
        m_teacherJoined = true;
        m_teacherName = name;
        serverlog::write(QStringLiteral("player joined as teacher: ") + name);
        return JoinResult::JoinedTeacher;
    }
    if (!m_studentJoined) {
        m_studentJoined = true;
        m_studentName = name;
        serverlog::write(QStringLiteral("player joined as student: ") + name);
        return JoinResult::JoinedStudent;
    }
    return JoinResult::RoomFull;
}

void GameRoom::handleMessage(Role sender, const QJsonObject& message)
{
    const QString type = message.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("hello")) {
        // hello от зарегистрированного игрока: рассылаем счётчик лобби,
        // а когда готовы оба — welcome каждому со своей ролью и старт уровня
        if (m_phase == Phase::Lobby) {
            sendLobbyState();
            if (m_teacherJoined && m_studentJoined)
                sendWelcomeAndStart();
        }
        return;
    }

    if (type == QStringLiteral("input")) {
        if (m_phase != Phase::Playing)
            return;
        InputState input;
        input.left = message.value(QStringLiteral("left")).toBool();
        input.right = message.value(QStringLiteral("right")).toBool();
        input.jump = message.value(QStringLiteral("jump")).toBool();
        if (sender == Role::Teacher)
            m_teacherInput = input;
        else
            m_studentInput = input;
        return;
    }

    if (type == QStringLiteral("restart")) {
        if (m_phase != Phase::Playing || !m_hasLevel)
            return;
        serverlog::write(QStringLiteral("restart requested"));
        restartLevel();
        // Отменяем отложенный переход на следующий уровень (если пауза 2 с
        // после levelComplete ещё не истекла)
        emit restartRequested();
        return;
    }

    // Неизвестные типы игнорируем с логом: сервер не должен падать
    serverlog::write(QStringLiteral("unknown message type ignored: ") + type);
}

void GameRoom::tick()
{
    // Вне фазы игры или во время паузы 2 секунды физика не считается
    if (m_phase != Phase::Playing || !m_hasLevel || m_levelDone)
        return;

    // Сервер авторитативен: физику считаем здесь по вводу клиентов
    stepWorld(m_world, m_teacherInput, m_studentInput, m_level, 1.0 / 30.0);
    ++m_tick;
    broadcastState();

    // Смерть любого игрока = перезапуск уровня
    if (!m_world.teacher.alive || !m_world.student.alive) {
        serverlog::write(QStringLiteral("player died, restarting level %1").arg(m_levelIndex + 1));
        startLevel(m_levelIndex);
        return;
    }

    // Победа: оба одновременно на своих выходах
    if (isLevelComplete(m_world)) {
        m_levelDone = true;
        QJsonObject message;
        message[QStringLiteral("type")] = QStringLiteral("levelComplete");
        message[QStringLiteral("index")] = m_levelIndex;
        broadcast(message);
        serverlog::write(QStringLiteral("level %1 complete").arg(m_levelIndex + 1));
        emit levelCompleted(m_levelIndex);
    }
}

void GameRoom::advanceLevel()
{
    if (!m_levelDone || m_phase != Phase::Playing)
        return;

    const int next = m_levelIndex + 1;
    if (next < levelCount()) {
        startLevel(next);
    } else {
        // Все уровни пройдены: сессия сдана
        QJsonObject message;
        message[QStringLiteral("type")] = QStringLiteral("gameOver");
        message[QStringLiteral("reason")] = QStringLiteral("session passed");
        broadcast(message);
        m_phase = Phase::Finished;
        m_hasLevel = false;
        serverlog::write(QStringLiteral("session passed"));
        emit sessionFinished();
    }
}

void GameRoom::playerLeft(Role role)
{
    // Освобождаем слот отключившегося игрока
    if (role == Role::Teacher) {
        m_teacherJoined = false;
        m_teacherName.clear();
    } else {
        m_studentJoined = false;
        m_studentName.clear();
    }

    // Сброс комнаты в Lobby; оставшийся игрок ждёт нового напарника
    m_phase = Phase::Lobby;
    m_hasLevel = false;
    m_levelDone = false;
    m_teacherInput = InputState{};
    m_studentInput = InputState{};

    // Сообщаем оставшемуся игроку об отключении напарника
    const Role survivor = (role == Role::Teacher) ? Role::Student : Role::Teacher;
    QJsonObject message;
    message[QStringLiteral("type")] = QStringLiteral("gameOver");
    message[QStringLiteral("reason")] = QStringLiteral("opponent disconnected");
    sendTo(survivor, message);
    serverlog::write(QStringLiteral("opponent disconnected, room reset to lobby"));
}

void GameRoom::setLevelsDir(const QString& dir)
{
    m_levelsDir = dir;
}

QString GameRoom::levelsDir() const
{
    return m_levelsDir;
}

GameRoom::Phase GameRoom::phase() const
{
    return m_phase;
}

bool GameRoom::isFull() const
{
    return m_teacherJoined && m_studentJoined;
}

int GameRoom::levelIndex() const
{
    return m_levelIndex;
}

const WorldState& GameRoom::world() const
{
    return m_world;
}

void GameRoom::sendTo(Role target, const QJsonObject& message)
{
    emit outgoing(target, message);
}

void GameRoom::broadcast(const QJsonObject& message)
{
    sendTo(Role::Teacher, message);
    sendTo(Role::Student, message);
}

void GameRoom::sendLobbyState()
{
    const int players = (m_teacherJoined ? 1 : 0) + (m_studentJoined ? 1 : 0);
    QJsonObject message;
    message[QStringLiteral("type")] = QStringLiteral("lobby");
    message[QStringLiteral("players")] = players;
    broadcast(message);
}

void GameRoom::sendWelcomeAndStart()
{
    // welcome каждому со своей ролью, затем запуск уровня 0
    QJsonObject teacherWelcome;
    teacherWelcome[QStringLiteral("type")] = QStringLiteral("welcome");
    teacherWelcome[QStringLiteral("role")] = QStringLiteral("teacher");
    sendTo(Role::Teacher, teacherWelcome);

    QJsonObject studentWelcome;
    studentWelcome[QStringLiteral("type")] = QStringLiteral("welcome");
    studentWelcome[QStringLiteral("role")] = QStringLiteral("student");
    sendTo(Role::Student, studentWelcome);

    m_phase = Phase::Playing;
    startLevel(0);
    emit gameStarted();
}

void GameRoom::startLevel(int index)
{
    const QString path = QDir(m_levelsDir).filePath(QStringLiteral("level%1.txt").arg(index + 1));
    Level level;
    QString error;
    if (!Level::loadFromFile(path, level, &error)) {
        serverlog::write(QStringLiteral("level load failed: ") + error);
        QJsonObject message;
        message[QStringLiteral("type")] = QStringLiteral("gameOver");
        message[QStringLiteral("reason")] = QStringLiteral("level load failed");
        broadcast(message);
        m_phase = Phase::Finished;
        m_hasLevel = false;
        emit sessionFinished();
        return;
    }

    m_level = level;
    m_levelIndex = index;
    m_world = makeInitialState(level);
    m_teacherInput = InputState{};
    m_studentInput = InputState{};
    m_tick = 0;
    m_levelDone = false;
    m_hasLevel = true;

    QJsonObject message;
    message[QStringLiteral("type")] = QStringLiteral("level");
    message[QStringLiteral("index")] = index;
    QJsonArray rows;
    for (const QString& row : level.rows())
        rows.append(row);
    message[QStringLiteral("rows")] = rows;
    broadcast(message);
    serverlog::write(QStringLiteral("level %1 loaded").arg(index + 1));
}

void GameRoom::restartLevel()
{
    startLevel(m_levelIndex);
}

void GameRoom::broadcastState()
{
    // {"type":"state","tick":n,"players":[...],"gateOpen":...,"collected":[...],"score":n}
    QJsonObject state;
    state[QStringLiteral("type")] = QStringLiteral("state");
    state[QStringLiteral("tick")] = static_cast<qint64>(m_tick);

    QJsonArray players;
    const PlayerState* states[2] = { &m_world.teacher, &m_world.student };
    for (const PlayerState* ps : states) {
        QJsonObject player;
        player[QStringLiteral("role")] =
            (ps->role == Role::Teacher) ? QStringLiteral("teacher") : QStringLiteral("student");
        player[QStringLiteral("x")] = ps->x;
        player[QStringLiteral("y")] = ps->y;
        player[QStringLiteral("alive")] = ps->alive;
        player[QStringLiteral("atExit")] = ps->atExit;
        players.append(player);
    }
    state[QStringLiteral("players")] = players;
    state[QStringLiteral("gateOpen")] = m_world.gateOpen;

    QJsonArray collected;
    for (const auto& cell : m_world.collected) {
        QJsonArray pair;
        pair.append(cell.first);
        pair.append(cell.second);
        collected.append(pair);
    }
    state[QStringLiteral("collected")] = collected;
    state[QStringLiteral("score")] = m_world.score;

    broadcast(state);
}
