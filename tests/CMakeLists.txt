# Тест каркаса: линковка с gamecore через GAMECORE_EXPORT
add_executable(tst_skeleton
    tst_skeleton.cpp
)
target_link_libraries(tst_skeleton PRIVATE Qt6::Test gamecore)
add_test(NAME skeleton COMMAND tst_skeleton)

# Уровни: загрузка, валидация, tileAt за границами, валидность файлов levels/
add_executable(tst_level
    tst_level.cpp
)
target_link_libraries(tst_level PRIVATE Qt6::Test gamecore)
add_test(NAME level COMMAND tst_level)

# Физика: падение, прыжок, стены, опасности, ворота, зачётки, победа
add_executable(tst_physics
    tst_physics.cpp
)
target_link_libraries(tst_physics PRIVATE Qt6::Test gamecore)
add_test(NAME physics COMMAND tst_physics)

# Протокол: сериализация/разбор, битый JSON, неизвестные типы
add_executable(tst_protocol
    tst_protocol.cpp
    ../client/protocol.cpp
    ../client/protocol.h
)
target_include_directories(tst_protocol PRIVATE ${CMAKE_SOURCE_DIR}/client)
target_link_libraries(tst_protocol PRIVATE Qt6::Test gamecore)
add_test(NAME protocol COMMAND tst_protocol)

# Переменные окружения: envOr
add_executable(tst_env
    tst_env.cpp
)
target_link_libraries(tst_env PRIVATE Qt6::Test gamecore)
add_test(NAME env COMMAND tst_env)

# Логика комнаты сервера: компилируем gameroom (без сокетов) в тест
add_executable(tst_roomlogic
    tst_roomlogic.cpp
    ../server/gameroom.cpp
    ../server/gameroom.h
)
target_include_directories(tst_roomlogic PRIVATE ${CMAKE_SOURCE_DIR}/server)
target_link_libraries(tst_roomlogic PRIVATE Qt6::Test gamecore)
add_test(NAME roomlogic COMMAND tst_roomlogic)

# Интеграция: уровень 1 проходится скриптованным вводом
add_executable(tst_walkthrough
    tst_walkthrough.cpp
)
target_link_libraries(tst_walkthrough PRIVATE Qt6::Test gamecore)
add_test(NAME walkthrough COMMAND tst_walkthrough)

# Проходимость уровней 2 и 3 (бот: прыжки, кнопка, ворота)
add_executable(tst_walkthrough23
    tst_walkthrough23.cpp
)
target_link_libraries(tst_walkthrough23 PRIVATE Qt6::Test gamecore)
add_test(NAME walkthrough23 COMMAND tst_walkthrough23)
