#ifndef GAMECORE_GLOBAL_H
#define GAMECORE_GLOBAL_H

#include <QtCore/QtGlobal>

#ifdef GAMECORE_LIBRARY
#  define GAMECORE_EXPORT Q_DECL_EXPORT
#else
#  define GAMECORE_EXPORT Q_DECL_IMPORT
#endif

#endif
