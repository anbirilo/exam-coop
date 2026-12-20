#ifndef SERVER_LOGGING_H
#define SERVER_LOGGING_H

#include <QDateTime>
#include <QString>

#include <cstdio>

namespace serverlog {

inline void write(const QString& text)
{
    const QString line = QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz "))
                         + text;
    std::fputs(qPrintable(line), stdout);
    std::fputc('\n', stdout);
    std::fflush(stdout);
}

}

#endif
