#ifndef SERVER_GAMEROOM_H
#define SERVER_GAMEROOM_H

#include <QJsonObject>
#include <QObject>
#include <QString>

#include "level.h"
#include "physics.h"
#include "types.h"

class GameRoom : public QObject {
    Q_OBJECT

public:

    enum class Phase { Lobby, Playing, Finished };

    enum class JoinResult { JoinedTeacher, JoinedStudent, RoomFull };

    explicit GameRoom(QObject* parent = nullptr);

    JoinResult join(const QString& name);

    void handleMessage(Role sender, const QJsonObject& message);

    void tick();

    void advanceLevel();

    void playerLeft(Role role);

    void setLevelsDir(const QString& dir);
    QString levelsDir() const;

    Phase phase() const;
    bool isFull() const;
    int levelIndex() const;
    const WorldState& world() const;

    static int levelCount() { return 3; }

signals:

    void outgoing(Role target, const QJsonObject& message);

    void gameStarted();

    void levelCompleted(int index);

    void sessionFinished();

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
    int m_levelIndex = 0;
    bool m_hasLevel = false;
    bool m_levelDone = false;
    Level m_level;
    WorldState m_world;
    InputState m_teacherInput;
    InputState m_studentInput;
    qint64 m_tick = 0;
};

#endif
