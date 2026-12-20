cmake_minimum_required(VERSION 3.16)

project(ExamCoop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network Test)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

enable_testing()

add_subdirectory(core)
add_subdirectory(server)
add_subdirectory(client)
add_subdirectory(tests)

add_custom_target(copy_levels ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/levels
            ${CMAKE_BINARY_DIR}/bin/levels
    COMMENT "Копирование levels -> bin/levels"
)

install(TARGETS gamecore exam_server exam_client
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION bin
        ARCHIVE DESTINATION lib)
install(DIRECTORY levels DESTINATION bin)

if (MINGW)
    get_filename_component(mingwBinDir "${CMAKE_CXX_COMPILER}" DIRECTORY)
    file(GLOB mingwRuntimeDlls
         "${mingwBinDir}/libgcc_s_*.dll"
         "${mingwBinDir}/libstdc++-6.dll"
         "${mingwBinDir}/libwinpthread-1.dll")
    install(FILES ${mingwRuntimeDlls} DESTINATION bin)
endif()
set_target_properties(exam_server exam_client PROPERTIES
    INSTALL_RPATH "$ORIGIN"
)
