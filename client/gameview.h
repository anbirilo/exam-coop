#ifndef CLIENT_GAMEVIEW_H
#define CLIENT_GAMEVIEW_H

#include <QHash>
#include <QPixmap>
#include <QPointF>
#include <QString>
#include <QWidget>

#include "protocol.h"

class NetworkClient;

struct SpriteFrame {
    QString key;
    bool mirror = false;
};

class GameView : public QWidget {
    Q_OBJECT

public:
    explicit GameView(NetworkClient* client, QWidget* parent = nullptr);

    void buildLevel(int index, const QStringList& rows);

    void updateState(const ClientSnapshot& snapshot);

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
    QStringList m_rows;
    int m_cols = 0;
    bool m_hasLevel = false;
    bool m_hasSnapshot = false;
    ClientSnapshot m_snapshot;
    bool m_keyLeft = false;
    bool m_keyRight = false;
    bool m_keyJump = false;

    QHash<QString, QPixmap> m_sprites;
    bool m_teacherPhoto = false;

    QPointF m_prevTeacher;
    QPointF m_prevStudent;
    bool m_havePrevTeacher = false;
    bool m_havePrevStudent = false;
    bool m_teacherFacingLeft = false;
    bool m_studentFacingLeft = false;
    SpriteFrame m_teacherFrame { QStringLiteral("teacher_idle"), false };
    SpriteFrame m_studentFrame { QStringLiteral("student_idle"), false };
};

#endif
