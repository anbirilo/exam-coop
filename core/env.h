#ifndef GAMECORE_ENV_H
#define GAMECORE_ENV_H

#include <QString>

#include "gamecore_global.h"

QString GAMECORE_EXPORT envOr(const char* name, const QString& def);

#endif
