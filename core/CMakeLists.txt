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

target_compile_definitions(gamecore PRIVATE GAMECORE_LIBRARY)

set_target_properties(gamecore PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

target_include_directories(gamecore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(gamecore PUBLIC Qt6::Core)
