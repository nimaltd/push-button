# Unity is vendored in test/unity. It is third party code, so it is built as its
# own target and is deliberately left out of this project's -Werror.
add_library(unity STATIC unity/unity.c)
target_include_directories(unity PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/unity)

# pb has no settings, so one build covers it all. The test file gives it the pins
# and the clock, and moves them by hand.
add_executable(test_pb test_pb.c)
target_link_libraries(test_pb PRIVATE pb unity)
target_include_directories(test_pb PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/stub)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    set(PB_WARNINGS -Wall -Wextra -Wpedantic -Werror -Wundef)
    target_compile_options(pb PRIVATE ${PB_WARNINGS})
    target_compile_options(test_pb PRIVATE ${PB_WARNINGS})
endif()

add_test(NAME pb COMMAND test_pb)
