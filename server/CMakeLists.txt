# exam_server — консольный сервер (QCoreApplication, без GUI)
add_executable(exam_server
    main.cpp
    gameroom.h
    gameroom.cpp
    gameserver.h
    gameserver.cpp
    logging.h
)

target_link_libraries(exam_server PRIVATE
    Qt6::Core
    Qt6::Network
    gamecore
)
