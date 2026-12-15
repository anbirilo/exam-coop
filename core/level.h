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

// Уровень: прямоугольная сетка тайлов из текстового файла.
// Символы:
//   '#' стена          '.' пусто
//   'C' кофе           (смертелен студенту)
//   'E' энергетик      (смертелен преподавателю)
//   'D' дедлайн        (смертелен обоим)
//   'T'/'S' выходы преподавателя/студента
//   'B' кнопка         'G' ворота (открываются кнопкой)
//   '*' зачётка        't'/'s' спавны преподавателя/студента
class GAMECORE_EXPORT Level {
public:
    // Разбирает строки уровня; при ошибке возвращает false и текст ошибки
    static bool loadFromRows(const QStringList& rows, Level& out, QString* error = nullptr);
    static bool loadFromFile(const QString& path, Level& out, QString* error = nullptr);

    int width() const { return m_width; }
    int height() const { return m_height; }

    // Тайл по координатам; за границами уровня считается стеной '#'
    QChar tileAt(int col, int row) const;

    // Левый верхний угол игрока в точке спавна (в тайловых координатах)
    QPointF spawn(Role role) const;

    // Координаты всех зачёток '*'
    QList<QPoint> credits() const { return m_credits; }

    // Исходные строки уровня
    QStringList rows() const { return m_rows; }

private:
    QStringList m_rows;
    int m_width = 0;
    int m_height = 0;
    QPointF m_spawnTeacher;   // клетка спавна (колонка, строка)
    QPointF m_spawnStudent;
    QList<QPoint> m_credits;
};

#endif // GAMECORE_LEVEL_H
