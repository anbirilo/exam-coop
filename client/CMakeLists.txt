# exam_client — GUI-клиент (QApplication + Qt Widgets, без консольного окна)
add_executable(exam_client WIN32
    main.cpp
    protocol.h
    protocol.cpp
    networkclient.h
    networkclient.cpp
    gameview.h
    gameview.cpp
    mainwindow.h
    mainwindow.cpp
    assets.qrc
)

target_link_libraries(exam_client PRIVATE
    Qt6::Widgets
    Qt6::Network
    gamecore
)
