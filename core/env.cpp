#include "env.h"

#include <QtGlobal>

QString envOr(const char* name, const QString& def)
{

    const QString value = qEnvironmentVariable(name);
    return value.isNull() ? def : value;
}
