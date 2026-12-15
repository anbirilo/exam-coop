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

# Заголовки core доступны всем, кто линкуется с gamecore (server, client, tests)
target_include_directories(gamecore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(gamecore PUBLIC Qt6::Core)
