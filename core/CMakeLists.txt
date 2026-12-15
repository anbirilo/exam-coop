# gamecore — динамическая библиотека с игровой логикой.
# Сеть и GUI здесь запрещены: только QtCore (зависимости добавляются по задачам).
add_library(gamecore SHARED
    gamecore.cpp
    env.cpp
    level.cpp
    physics.cpp
    gamecore.h
    gamecore_global.h
    env.h
    types.h
    level.h
    physics.h
)

# GAMECORE_LIBRARY включает экспорт символов (Q_DECL_EXPORT) при сборке библиотеки
target_compile_definitions(gamecore PRIVATE GAMECORE_LIBRARY)

# Скрытие символов по умолчанию под GCC/Clang (Linux/macOS): наружу видны
# только то, что помечено GAMECORE_EXPORT. Под MSVC/MinGW то же самое делают
# Q_DECL_EXPORT/Q_DECL_IMPORT из gamecore_global.h.
set_target_properties(gamecore PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

# Заголовки core доступны всем, кто линкуется с gamecore (server, client, tests)
target_include_directories(gamecore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(gamecore PUBLIC Qt6::Core)
