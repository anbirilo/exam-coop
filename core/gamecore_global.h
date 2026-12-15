#ifndef GAMECORE_GLOBAL_H
#define GAMECORE_GLOBAL_H

#include <QtCore/QtGlobal>

// Экспорт/импорт символов динамической библиотеки gamecore.
// При сборке самой библиотеки определён GAMECORE_LIBRARY — символы экспортируются.
// При использовании библиотеки (server/client) символы импортируются.
#ifdef GAMECORE_LIBRARY
#  define GAMECORE_EXPORT Q_DECL_EXPORT
#else
#  define GAMECORE_EXPORT Q_DECL_IMPORT
#endif

#endif // GAMECORE_GLOBAL_H
