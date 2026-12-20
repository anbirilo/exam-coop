#ifndef GAMECORE_LEVEL_H
#define GAMECORE_LEVEL_H

#include <QChar>
#include <QList>
#include <QPointF>
#include <QPoint>
#include <QString>
#include <QStringList>

#include "gamecore_global.h"
#include "types.h"

class GAMECORE_EXPORT Level {
public:

    static bool loadFromRows(const QStringList& rows, Level& out, QString* error = nullptr);
    static bool loadFromFile(const QString& path, Level& out, QString* error = nullptr);

    int width() const { return m_width; }
    int height() const { return m_height; }

    QChar tileAt(int col, int row) const;

    QPointF spawn(Role role) const;

    QList<QPoint> credits() const { return m_credits; }

    QStringList rows() const { return m_rows; }

private:
    QStringList m_rows;
    int m_width = 0;
    int m_height = 0;
    QPointF m_spawnTeacher;
    QPointF m_spawnStudent;
    QList<QPoint> m_credits;
};

#endif
