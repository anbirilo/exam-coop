#include "level.h"

#include <QFile>
#include <QTextStream>

namespace {

QStringList stripCarriageReturns(const QStringList& rows)
{
    QStringList result;
    result.reserve(rows.size());
    for (QString row : rows) {
        while (row.endsWith(QLatin1Char('\r')))
            row.chop(1);
        result.append(row);
    }
    return result;
}

}

bool Level::loadFromRows(const QStringList& rawRows, Level& out, QString* error)
{

    auto fail = [error](const QString& message) {
        if (error)
            *error = message;
        return false;
    };

    const QStringList rows = stripCarriageReturns(rawRows);
    if (rows.isEmpty())
        return fail(QStringLiteral("Уровень пуст: нет ни одной строки"));

    const int width = rows.first().length();
    if (width == 0)
        return fail(QStringLiteral("Уровень пуст: строки не содержат символов"));
    for (int r = 0; r < rows.size(); ++r) {
        if (rows.at(r).length() != width) {
            return fail(QStringLiteral("Строка %1 имеет длину %2, ожидалось %3 (сетка не прямоугольная)")
                            .arg(r)
                            .arg(rows.at(r).length())
                            .arg(width));
        }
    }

    int teacherSpawns = 0;
    int studentSpawns = 0;
    int teacherExits = 0;
    int studentExits = 0;
    for (const QString& row : rows) {
        for (const QChar tile : row) {
            switch (tile.toLatin1()) {
            case 't': ++teacherSpawns; break;
            case 's': ++studentSpawns; break;
            case 'T': ++teacherExits; break;
            case 'S': ++studentExits; break;
            default: break;
            }
        }
    }
    if (teacherSpawns != 1)
        return fail(QStringLiteral("Ожидался ровно один спавн преподавателя 't', найдено %1").arg(teacherSpawns));
    if (studentSpawns != 1)
        return fail(QStringLiteral("Ожидался ровно один спавн студента 's', найдено %1").arg(studentSpawns));
    if (teacherExits != 1)
        return fail(QStringLiteral("Ожидался ровно один выход преподавателя 'T', найдено %1").arg(teacherExits));
    if (studentExits != 1)
        return fail(QStringLiteral("Ожидался ровно один выход студента 'S', найдено %1").arg(studentExits));

    Level parsed;
    parsed.m_rows = rows;
    parsed.m_width = width;
    parsed.m_height = rows.size();
    for (int r = 0; r < rows.size(); ++r) {
        const QString& row = rows.at(r);
        for (int c = 0; c < row.length(); ++c) {
            switch (row.at(c).toLatin1()) {
            case 't': parsed.m_spawnTeacher = QPointF(c, r); break;
            case 's': parsed.m_spawnStudent = QPointF(c, r); break;
            case '*': parsed.m_credits.append(QPoint(c, r)); break;
            default: break;
            }
        }
    }

    out = parsed;
    if (error)
        error->clear();
    return true;
}

bool Level::loadFromFile(const QString& path, Level& out, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error)
            *error = QStringLiteral("Не удалось открыть файл уровня \"%1\": %2")
                         .arg(path, file.errorString());
        return false;
    }
    QTextStream stream(&file);
    QStringList rows;
    while (!stream.atEnd())
        rows.append(stream.readLine());
    return loadFromRows(rows, out, error);
}

QChar Level::tileAt(int col, int row) const
{

    if (col < 0 || col >= m_width || row < 0 || row >= m_height)
        return QLatin1Char('#');
    return m_rows.at(row).at(col);
}

QPointF Level::spawn(Role role) const
{
    const QPointF cell = (role == Role::Teacher) ? m_spawnTeacher : m_spawnStudent;

    return QPointF(cell.x() + (1.0 - kPlayerWidth) / 2.0,
                   cell.y() + (1.0 - kPlayerHeight));
}
