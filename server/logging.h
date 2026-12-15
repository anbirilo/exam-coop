#ifndef SERVER_LOGGING_H
#define SERVER_LOGGING_H

#include <QDateTime>
#include <QString>

#include <cstdio>

// Логи сервера: контракт требует вывод в stdout с метками времени
// (qInfo/qDebug по умолчанию уходят в stderr, поэтому пишем в stdout напрямую).
namespace serverlog {

inline void write(const QString& text)
{
    const QString line = QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz "))
                         + text;
    std::fputs(qPrintable(line), stdout);
    std::fputc('\n', stdout);
    std::fflush(stdout);
}

} // namespace serverlog

#endif // SERVER_LOGGING_H
