#include "gameview.h"

#include <QKeyEvent>
#include <QPainter>

#include "networkclient.h"

namespace {

// Цвет тайлов (простые прямоугольники, без внешних картинок)
QColor tileColor(QChar tile)
{
    if (tile == QLatin1Char('#'))
        return QColor(96, 96, 102);        // стена — серая
    if (tile == QLatin1Char('C'))
        return QColor(121, 68, 26);        // кофе — коричневый
    if (tile == QLatin1Char('E'))
        return QColor(40, 150, 70);        // энергетик — зелёный
    if (tile == QLatin1Char('D'))
        return QColor(178, 44, 44);        // дедлайн — красный
    if (tile == QLatin1Char('T'))
        return QColor(52, 104, 192);       // выход преподавателя — синий
    if (tile == QLatin1Char('S'))
        return QColor(156, 64, 176);       // выход студента — фиолетовый
    if (tile == QLatin1Char('B'))
        return QColor(206, 182, 42);       // кнопка — жёлтая
    if (tile == QLatin1Char('G'))
        return QColor(232, 168, 32);       // ворота — янтарные
    return QColor(32, 32, 38);
}

bool tileNeedsGlyph(QChar tile)
{
    return tile == QLatin1Char('C') || tile == QLatin1Char('E')
        || tile == QLatin1Char('D') || tile == QLatin1Char('B')
        || tile == QLatin1Char('G') || tile == QLatin1Char('T')
        || tile == QLatin1Char('S');
}

} // namespace

GameView::GameView(NetworkClient* client, QWidget* parent)
    : QWidget(parent)
    , m_client(client)
{
    setFocusPolicy(Qt::StrongFocus);
}

void GameView::buildLevel(int index, const QStringList& rows)
{
    Q_UNUSED(index);
    m_rows = rows;
    m_cols = rows.isEmpty() ? 0 : rows.first().size();
    m_hasLevel = !rows.isEmpty();
    m_hasSnapshot = false;
    update();
}

void GameView::updateState(const ClientSnapshot& snapshot)
{
    m_snapshot = snapshot;
    m_hasSnapshot = true;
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
    m_client->sendInput(input); // сам клиент шлёт только при изменении ввода
}

void GameView::keyPressEvent(QKeyEvent* event)
{
    // Автоповтор клавиатуры не должен сбивать состояние ввода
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

void GameView::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.fillRect(rect(), QColor(32, 32, 38));

    if (!m_hasLevel || m_cols <= 0)
        return;

    // Размер тайла масштабируется под размер окна
    const int tile = qMin(width() / m_cols, height() / static_cast<int>(m_rows.size()));
    if (tile < 2)
        return;
    const int offsetX = (width() - tile * m_cols) / 2;
    const int offsetY = (height() - tile * static_cast<int>(m_rows.size())) / 2;

    // Тайлы уровня
    for (int r = 0; r < m_rows.size(); ++r) {
        const QString& row = m_rows.at(r);
        for (int c = 0; c < row.size(); ++c) {
            const QChar tileChar = row.at(c);
            if (tileChar == QLatin1Char('.') || tileChar == QLatin1Char('t')
                || tileChar == QLatin1Char('s')) {
                continue; // пустые клетки и спавны не рисуем
            }
            const QRect cell(offsetX + c * tile, offsetY + r * tile, tile, tile);
            const QColor color = tileColor(tileChar);
            if (tileChar == QLatin1Char('*')) {
                // зачётка — золотой кружок
                painter.setBrush(QColor(240, 200, 60));
                painter.setPen(QColor(140, 110, 20));
                painter.drawEllipse(cell.adjusted(tile / 4, tile / 4, -tile / 4, -tile / 4));
                continue;
            }
            painter.setBrush(color);
            if (tileChar == QLatin1Char('G') && m_hasSnapshot && m_snapshot.gateOpen) {
                // открытые ворота: только рамка, можно пройти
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

    // Игроки по данным сервера
    if (!m_hasSnapshot)
        return;
    drawPlayer(painter, m_snapshot.teacher, tile, offsetX, offsetY,
               QStringLiteral("Препод"), QColor(214, 88, 58));
    drawPlayer(painter, m_snapshot.student, tile, offsetX, offsetY,
               QStringLiteral("Студент"), QColor(64, 132, 206));
}

void GameView::drawPlayer(QPainter& painter, const PlayerState& player,
                          int tile, int offsetX, int offsetY,
                          const QString& label, const QColor& color) const
{
    // Координаты игрока — в тайлах, (x, y) — левый верхний угол тела
    if (!player.alive)
        return;
    const QRectF body(offsetX + player.x * tile, offsetY + player.y * tile,
                      0.8 * tile, 0.9 * tile);
    painter.setBrush(color);
    painter.setPen(QColor(20, 20, 20));
    painter.drawRoundedRect(body, tile * 0.15, tile * 0.15);

    // Подпись роли над игроком
    QFont font = painter.font();
    font.setPixelSize(qMax(9, tile / 2));
    painter.setFont(font);
    painter.setPen(Qt::white);
    const QRectF labelRect(body.left() - tile * 0.6, body.top() - tile * 0.45,
                           body.width() + tile * 1.2, tile * 0.45);
    painter.drawText(labelRect, Qt::AlignHCenter | Qt::AlignBottom, label);
}
