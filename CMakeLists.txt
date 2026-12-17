cmake_minimum_required(VERSION 3.16)

# Корневой файл сборки проекта «Сессия вдвоём» (кооперативный платформер, клон «Огонь и Вода»)
project(ExamCoop LANGUAGES CXX)

# Стандарт C++17 обязателен для всех целей проекта
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Автоматическая обработка Qt-файлов: moc (сигналы/слоты), uic (формы), rcc (ресурсы)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Компоненты Qt, используемые проектом: ядро, виджеты (GUI), сеть, тесты
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network Test)

# Все exe и dll/so кладём в одну папку: на Windows exe находит dll рядом с собой
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Регистрация тестов через add_test и запуск через ctest
enable_testing()

add_subdirectory(core)
add_subdirectory(server)
add_subdirectory(client)
add_subdirectory(tests)

# Текстовые уровни должны лежать рядом с бинарниками: их читает сервер
add_custom_target(copy_levels ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/levels
            ${CMAKE_BINARY_DIR}/bin/levels
    COMMENT "Копирование levels -> bin/levels"
)

# ---------------------------------------------------------------------------
# Установка: бинарники и уровни в одну папку <prefix>/bin, чтобы exe находил
# dll/so рядом. На Linux rpath $ORIGIN позволяет запускать из bin без
# LD_LIBRARY_PATH.
# ---------------------------------------------------------------------------
install(TARGETS gamecore exam_server exam_client
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION bin
        ARCHIVE DESTINATION lib)
install(DIRECTORY levels DESTINATION bin)

# Рантайм MinGW (libgcc/libstdc++/winpthread) кладём рядом с бинарниками:
# windeployqt их не копирует, а на машине без установленного компилятора
# без них exe не запустится («система не обнаружила libgcc_s_seh-1.dll»)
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
