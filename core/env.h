#ifndef GAMECORE_ENV_H
#define GAMECORE_ENV_H

#include <QString>

#include "gamecore_global.h"

// Возвращает значение переменной окружения name.
// Если переменная не задана — возвращает значение по умолчанию def.
// Используется для GAME_SERVER_HOST / GAME_SERVER_PORT.
QString GAMECORE_EXPORT envOr(const char* name, const QString& def);

#endif // GAMECORE_ENV_H
