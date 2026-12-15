#ifndef SERVER_GAMEROOM_H
#define SERVER_GAMEROOM_H

#include <QJsonObject>
#include <QObject>
#include <QString>

#include "level.h"
#include "physics.h"
#include "types.h"

// Логика игровой комнаты БЕЗ сокетов: сетевой слой (GameServer) доставляет
// сообщения клиентов и рассылает то, что комната выпускает через сигнал
// outgoing(). Метод handleMessage(Role, const QJsonObject&) не зависит от
// QTcpSocket, поэтому комнату можно тестировать отдельно (Промпт 6).
class GameRoom : public QObject {
    Q_OBJECT

public:
    // Фаза комнаты: ожидание игроков / игра / сессия завершена
    enum class Phase { Lobby, Playing, Finished };

    // Результат регистрации: роли назначаются по порядку подключения
    enum class JoinResult { JoinedTeacher, JoinedStudent, RoomFull };

    explicit GameRoom(QObject* parent = nullptr);

    // Первый подключившийся становится Teacher, второй Student, третий получает отказ
    JoinResult join(const QString& name);

    // Обработка сообщения клиента (hello/input/restart) от уже зарегистрированной роли
    void handleMessage(Role sender, const QJsonObject& message);

    // Один шаг игры: вызывается сетевым слоем по таймеру 33 мс (30 Гц)
    void tick();

    // Вызывается сетевым слоем через 2 секунды после levelComplete:
    // загружает следующий уровень или завершает сессию
    void advanceLevel();

    // Игрок отключился: его слот освобождается, комната сбрасывается в Lobby,
    // оставшемуся игроку отправляется gameOver "opponent disconnected"
    void playerLeft(Role role);

    // Папка с файлами уровней (по умолчанию levels рядом с exe)
    void setLevelsDir(const QString& dir);
    QString levelsDir() const;

    Phase phase() const;
    bool isFull() const;
    int levelIndex() const;
    const WorldState& world() const;

    // Всего уровней в сессии: level1..level3.txt
    static int levelCount() { return 3; }

signals:
    // Комната просит доставить сообщение конкретному игроку
    void outgoing(Role target, const QJsonObject& message);

    // Оба подключились, уровень загружен: сетевой слой запускает таймер тиков
    void gameStarted();

    // Уровень пройден: сетевой слой ставит таймер на 2 секунды до следующего
    void levelCompleted(int index);

    // Сессия завершена (все уровни пройдены): сетевой слой останавливает таймеры
    void sessionFinished();

    // Клиент запросил рестарт: сетевой слой отменяет отложенный переход
    // на следующий уровень, если он был запланирован
    void restartRequested();

private:
    void sendTo(Role target, const QJsonObject& message);
    void broadcast(const QJsonObject& message);
    void broadcastState();
    void sendLobbyState();
    void sendWelcomeAndStart();
    void startLevel(int index);
    void restartLevel();

    Phase m_phase = Phase::Lobby;
    bool m_teacherJoined = false;
    bool m_studentJoined = false;
    QString m_teacherName;
    QString m_studentName;

    QString m_levelsDir;
    int m_levelIndex = 0;       // 0..2
    bool m_hasLevel = false;
    bool m_levelDone = false;   // уровень пройден, ждём 2 секунды до следующего
    Level m_level;
    WorldState m_world;
    InputState m_teacherInput;  // последний полученный ввод каждого игрока
    InputState m_studentInput;
    qint64 m_tick = 0;
};

#endif // SERVER_GAMEROOM_H
