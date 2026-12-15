#include "env.h"

#include <QtGlobal>

QString envOr(const char* name, const QString& def)
{
    // qEnvironmentVariable возвращает нулевую QString, если переменная не задана.
    const QString value = qEnvironmentVariable(name);
    return value.isNull() ? def : value;
}
