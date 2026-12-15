# exam_client — GUI-клиент (QApplication + Qt Widgets)
add_executable(exam_client
    main.cpp
    protocol.h
    protocol.cpp
    networkclient.h
    networkclient.cpp
)

target_link_libraries(exam_client PRIVATE
    Qt6::Widgets
    Qt6::Network
    gamecore
)
