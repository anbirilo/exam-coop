# Тест каркаса: линковка с gamecore через GAMECORE_EXPORT
add_executable(tst_skeleton
    tst_skeleton.cpp
)

target_link_libraries(tst_skeleton PRIVATE
    Qt6::Test
    gamecore
)

add_test(NAME skeleton COMMAND tst_skeleton)
