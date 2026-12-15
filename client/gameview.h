#ifndef CLIENT_GAMEVIEW_H
#define CLIENT_GAMEVIEW_H

#include <QWidget>

#include "protocol.h"

class NetworkClient;

// Игровое поле: рисует уровень и игроков по данным с сервера (только
// отрисовка, никакой игровой логики). Принимает клавиатурный ввод
// (стрелки/A-D/W/Space/R) и отправляет его через NetworkClient.
class GameView : public QWidget {
    Q_OBJECT

public:
    explicit GameView(NetworkClient* client, QWidget* parent = nullptr);

    // Построить сцену из строк уровня (по сигналу levelReceived)
    void buildLevel(int index, const QStringList& rows);

    // Обновить состояние игроков (по сигналу stateReceived)
    void updateState(const ClientSnapshot& snapshot);

    // Сбросить нажатия и сообщить серверу пустой ввод
    void clearInput();

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    void applyKeys();
    void drawPlayer(QPainter& painter, const PlayerState& player,
                    int tile, int offsetX, int offsetY,
                    const QString& label, const QColor& color) const;

    NetworkClient* m_client = nullptr;
    QStringList m_rows;      // строки текущего уровня
    int m_cols = 0;          // ширина уровня в тайлах
    bool m_hasLevel = false;
    bool m_hasSnapshot = false;
    ClientSnapshot m_snapshot;
    bool m_keyLeft = false;
    bool m_keyRight = false;
    bool m_keyJump = false;
};

#endif // CLIENT_GAMEVIEW_H
