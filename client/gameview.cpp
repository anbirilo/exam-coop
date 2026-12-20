#include "gameview.h"

#include <QDebug>
#include <QFile>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QPainter>

#include "networkclient.h"

namespace {

QColor tileColor(QChar tile)
{
    if (tile == QLatin1Char('#'))
        return QColor(96, 96, 102);
    if (tile == QLatin1Char('C'))
        return QColor(121, 68, 26);
    if (tile == QLatin1Char('E'))
        return QColor(40, 150, 70);
    if (tile == QLatin1Char('D'))
        return QColor(178, 44, 44);
    if (tile == QLatin1Char('T'))
        return QColor(52, 104, 192);
    if (tile == QLatin1Char('S'))
        return QColor(156, 64, 176);
    if (tile == QLatin1Char('B'))
        return QColor(206, 182, 42);
    if (tile == QLatin1Char('G'))
        return QColor(232, 168, 32);
    return QColor(32, 32, 38);
}

bool tileNeedsGlyph(QChar tile)
{
    return tile == QLatin1Char('C') || tile == QLatin1Char('E')
        || tile == QLatin1Char('D') || tile == QLatin1Char('B')
        || tile == QLatin1Char('G') || tile == QLatin1Char('T')
        || tile == QLatin1Char('S');
}

constexpr int kWalkFrameTicks = 4;

constexpr double kMoveEps = 0.02;

}

GameView::GameView(NetworkClient* client, QWidget* parent)
    : QWidget(parent)
    , m_client(client)
{
    setFocusPolicy(Qt::StrongFocus);
    loadSprites();
}

void GameView::loadSprites()
{

    static const char* names[] = {
        "tile_wall", "tile_coffee", "tile_energy", "tile_deadline",
        "tile_exit_teacher", "tile_exit_student", "tile_button",
        "tile_gate_closed", "tile_gate_open", "item_credit",
        "teacher_idle", "teacher_walk1", "teacher_walk2", "teacher_jump",
        "student_idle", "student_walk1", "student_walk2", "student_jump",
        "teacher_photo",
    };
    for (const char* name : names) {
        const QString path = QStringLiteral(":/assets/%1.png").arg(QLatin1String(name));
        if (QFile::exists(path)) {
            const QPixmap pixmap(path);
            if (!pixmap.isNull()) {
                m_sprites.insert(QString::fromLatin1(name), pixmap);
                continue;
            }
        }
        qWarning() << "GameView: спрайт не найден, используется запасной прямоугольник:"
                   << path;
    }

    m_teacherPhoto = m_sprites.contains(QStringLiteral("teacher_photo"));
}

void GameView::buildLevel(int index, const QStringList& rows)
{
    Q_UNUSED(index);
    m_rows = rows;
    m_cols = rows.isEmpty() ? 0 : rows.first().size();
    m_hasLevel = !rows.isEmpty();
    m_havePrevTeacher = false;
    m_havePrevStudent = false;
    m_hasSnapshot = false;
    update();
}

void GameView::updateState(const ClientSnapshot& snapshot)
{
    m_snapshot = snapshot;
    m_hasSnapshot = true;

    auto animate = [&](const PlayerState& player, QPointF& prev, bool& havePrev,
                       bool& facingLeft, const QString& base) {
        SpriteFrame frame;
        frame.key = base + QStringLiteral("_idle");
        frame.mirror = facingLeft;
        if (havePrev) {
            const double dx = player.x - prev.x();
            const double dy = player.y - prev.y();
            if (qAbs(dy) > kMoveEps) {
                frame.key = base + QStringLiteral("_jump");
            } else if (qAbs(dx) > kMoveEps) {
                facingLeft = dx < 0;
                frame.mirror = facingLeft;
                const int frameIndex =
                    (static_cast<int>(snapshot.tick) / kWalkFrameTicks) % 2;
                frame.key = base
                    + (frameIndex ? QStringLiteral("_walk1")
                                  : QStringLiteral("_walk2"));
            }
        }
        prev = QPointF(player.x, player.y);
        havePrev = true;
        return frame;
    };

    m_teacherFrame = animate(m_snapshot.teacher, m_prevTeacher, m_havePrevTeacher,
                             m_teacherFacingLeft, QStringLiteral("teacher"));

    if (m_teacherPhoto)
        m_teacherFrame.key = QStringLiteral("teacher_photo");
    m_studentFrame = animate(m_snapshot.student, m_prevStudent, m_havePrevStudent,
                             m_studentFacingLeft, QStringLiteral("student"));
    update();
}

void GameView::clearInput()
{
    m_keyLeft = false;
    m_keyRight = false;
    m_keyJump = false;
    if (m_client)
        m_client->sendInput(InputState{});
}

void GameView::applyKeys()
{
    if (!m_client)
        return;
    InputState input;
    input.left = m_keyLeft;
    input.right = m_keyRight;
    input.jump = m_keyJump;
    m_client->sendInput(input);
}

void GameView::keyPressEvent(QKeyEvent* event)
{

    if (!event->isAutoRepeat()) {
        switch (event->key()) {
        case Qt::Key_Left:
        case Qt::Key_A:
            m_keyLeft = true;
            applyKeys();
            return;
        case Qt::Key_Right:
        case Qt::Key_D:
            m_keyRight = true;
            applyKeys();
            return;
        case Qt::Key_Up:
        case Qt::Key_W:
        case Qt::Key_Space:
            m_keyJump = true;
            applyKeys();
            return;
        case Qt::Key_R:
            if (m_client)
                m_client->sendRestart();
            return;
        default:
            break;
        }
    }
    QWidget::keyPressEvent(event);
}

void GameView::keyReleaseEvent(QKeyEvent* event)
{
    if (!event->isAutoRepeat()) {
        switch (event->key()) {
        case Qt::Key_Left:
        case Qt::Key_A:
            m_keyLeft = false;
            applyKeys();
            return;
        case Qt::Key_Right:
        case Qt::Key_D:
            m_keyRight = false;
            applyKeys();
            return;
        case Qt::Key_Up:
        case Qt::Key_W:
        case Qt::Key_Space:
            m_keyJump = false;
            applyKeys();
            return;
        default:
            break;
        }
    }
    QWidget::keyReleaseEvent(event);
}

QString GameView::spriteKeyForTile(QChar tile) const
{
    if (tile == QLatin1Char('#'))
        return QStringLiteral("tile_wall");
    if (tile == QLatin1Char('C'))
        return QStringLiteral("tile_coffee");
    if (tile == QLatin1Char('E'))
        return QStringLiteral("tile_energy");
    if (tile == QLatin1Char('D'))
        return QStringLiteral("tile_deadline");
    if (tile == QLatin1Char('T'))
        return QStringLiteral("tile_exit_teacher");
    if (tile == QLatin1Char('S'))
        return QStringLiteral("tile_exit_student");
    if (tile == QLatin1Char('B'))
        return QStringLiteral("tile_button");
    if (tile == QLatin1Char('*'))
        return QStringLiteral("item_credit");
    if (tile == QLatin1Char('G'))
        return (m_hasSnapshot && m_snapshot.gateOpen)
                   ? QStringLiteral("tile_gate_open")
                   : QStringLiteral("tile_gate_closed");
    return QString();
}

bool GameView::drawSprite(QPainter& painter, const QString& key,
                          const QRectF& rect, bool mirror) const
{
    const auto it = m_sprites.constFind(key);
    if (it == m_sprites.constEnd() || it.value().isNull())
        return false;
    if (mirror) {
        painter.save();
        painter.translate(rect.center());
        painter.scale(-1.0, 1.0);
        const QRect centered(-static_cast<int>(rect.width()) / 2,
                             -static_cast<int>(rect.height()) / 2,
                             static_cast<int>(rect.width()),
                             static_cast<int>(rect.height()));
        painter.drawPixmap(centered, it.value());
        painter.restore();
    } else {
        painter.drawPixmap(rect.toRect(), it.value());
    }
    return true;
}

void GameView::drawPlayer(QPainter& painter, const PlayerState& player,
                          int tile, int offsetX, int offsetY,
                          const QString& label, const QColor& color,
                          const SpriteFrame& frame) const
{

    if (!player.alive)
        return;
    const QRectF body(offsetX + player.x * tile, offsetY + player.y * tile,
                      0.8 * tile, 0.9 * tile);
    if (!drawSprite(painter, frame.key, body, frame.mirror)) {

        painter.setBrush(color);
        painter.setPen(QColor(20, 20, 20));
        painter.drawRoundedRect(body, tile * 0.15, tile * 0.15);
    }

    QFont font = painter.font();
    font.setPixelSize(qMax(9, tile / 2));
    painter.setFont(font);
    painter.setPen(Qt::white);
    const QRectF labelRect(body.left() - tile * 0.6, body.top() - tile * 0.45,
                           body.width() + tile * 1.2, tile * 0.45);
    painter.drawText(labelRect, Qt::AlignHCenter | Qt::AlignBottom, label);
}

void GameView::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter painter(this);

    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);

    QLinearGradient gradient(rect().topLeft(), rect().bottomLeft());
    gradient.setColorAt(0.0, QColor(40, 42, 62));
    gradient.setColorAt(1.0, QColor(22, 23, 34));
    painter.fillRect(rect(), gradient);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(52, 54, 76));
    for (int y = rect().top() + 12; y < rect().height() - 12; y += 36) {
        for (int x = rect().left() + 8; x < rect().width() - 16; x += 44) {
            painter.drawRect(x, y, 26, 10);
            painter.drawRect(x + 11, y + 10, 4, 8);
        }
    }

    if (!m_hasLevel || m_cols <= 0)
        return;

    const int tile = qMin(width() / m_cols, height() / static_cast<int>(m_rows.size()));
    if (tile < 2)
        return;
    const int offsetX = (width() - tile * m_cols) / 2;
    const int offsetY = (height() - tile * static_cast<int>(m_rows.size())) / 2;

    for (int r = 0; r < m_rows.size(); ++r) {
        const QString& row = m_rows.at(r);
        for (int c = 0; c < row.size(); ++c) {
            const QChar tileChar = row.at(c);
            if (tileChar == QLatin1Char('.') || tileChar == QLatin1Char('t')
                || tileChar == QLatin1Char('s')) {
                continue;
            }
            const QRect cell(offsetX + c * tile, offsetY + r * tile, tile, tile);
            const QString spriteKey = spriteKeyForTile(tileChar);
            if (drawSprite(painter, spriteKey, cell, false))
                continue;

            const QColor color = tileColor(tileChar);
            if (tileChar == QLatin1Char('*')) {
                painter.setBrush(QColor(240, 200, 60));
                painter.setPen(QColor(140, 110, 20));
                painter.drawEllipse(cell.adjusted(tile / 4, tile / 4, -tile / 4, -tile / 4));
                continue;
            }
            painter.setBrush(color);
            if (tileChar == QLatin1Char('G') && m_hasSnapshot && m_snapshot.gateOpen) {
                painter.setPen(QPen(color, qMax(1, tile / 8), Qt::DashLine));
                painter.drawRect(cell.adjusted(1, 1, -1, -1));
                continue;
            }
            painter.setPen(Qt::black);
            painter.drawRect(cell.adjusted(0, 0, -1, -1));
            if (tileNeedsGlyph(tileChar)) {
                QFont font = painter.font();
                font.setPixelSize(qMax(8, tile * 2 / 3));
                painter.setFont(font);
                painter.setPen(QColor(255, 255, 255, 190));
                painter.drawText(cell, Qt::AlignCenter, QString(tileChar));
            }
        }
    }

    if (!m_hasSnapshot)
        return;
    drawPlayer(painter, m_snapshot.teacher, tile, offsetX, offsetY,
               QStringLiteral("Препод"), QColor(214, 88, 58), m_teacherFrame);
    drawPlayer(painter, m_snapshot.student, tile, offsetX, offsetY,
               QStringLiteral("Студент"), QColor(64, 132, 206), m_studentFrame);
}
