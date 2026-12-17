#ifndef CLIENT_GAMEVIEW_H
#define CLIENT_GAMEVIEW_H

#include <QHash>
#include <QPixmap>
#include <QPointF>
#include <QString>
#include <QWidget>

#include "protocol.h"

class NetworkClient;

// Кадр анимации персонажа: ключ спрайта и направление (зеркалирование)
struct SpriteFrame {
    QString key;
    bool mirror = false;
};

// Игровое поле: рисует уровень и игроков пиксельными спрайтами (данные
// приходят только от сервера, игровой логики здесь нет). Принимает
// клавиатурный ввод (стрелки/A-D/W/Space/R) и отправляет через NetworkClient.
// Если спрайты не загрузились — откат на цветные прямоугольники.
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
    void loadSprites();
    void applyKeys();
    bool drawSprite(QPainter& painter, const QString& key,
                    const QRectF& rect, bool mirror) const;
    void drawPlayer(QPainter& painter, const PlayerState& player,
                    int tile, int offsetX, int offsetY,
                    const QString& label, const QColor& color,
                    const SpriteFrame& frame) const;
    QString spriteKeyForTile(QChar tile) const;

    NetworkClient* m_client = nullptr;
    QStringList m_rows;      // строки текущего уровня
    int m_cols = 0;          // ширина уровня в тайлах
    bool m_hasLevel = false;
    bool m_hasSnapshot = false;
    ClientSnapshot m_snapshot;
    bool m_keyLeft = false;
    bool m_keyRight = false;
    bool m_keyJump = false;

    // Спрайты, загруженные из ресурсов один раз при старте
    QHash<QString, QPixmap> m_sprites;
    bool m_teacherPhoto = false; // портрет преподавателя из фото загрузился

    // Анимация игроков: кадр выбирается на клиенте по разнице снапшотов
    QPointF m_prevTeacher;
    QPointF m_prevStudent;
    bool m_havePrevTeacher = false;
    bool m_havePrevStudent = false;
    bool m_teacherFacingLeft = false;
    bool m_studentFacingLeft = false;
    SpriteFrame m_teacherFrame { QStringLiteral("teacher_idle"), false };
    SpriteFrame m_studentFrame { QStringLiteral("student_idle"), false };
};

#endif // CLIENT_GAMEVIEW_H
