cmake_minimum_required(VERSION 3.16)

# The version is written once, in libnima.yml, so there is none here.
project(pb
    LANGUAGES   C
    DESCRIPTION "Push buttons on any GPIO pin, on the STM32 HAL: debounced, with long press and repeat"
    HOMEPAGE_URL "https://github.com/nimaltd/pb")

option(PB_BUILD_TESTS "Build the host unit tests" OFF)

# pb.h includes the platform main.h, which it does not ship, for the HAL's
# GPIO. Point PB_CONFIG_DIR at the folder holding it, normally Core/Inc in a
# CubeMX project. The tests supply a stub instead.
if(PB_BUILD_TESTS AND NOT DEFINED PB_CONFIG_DIR)
    set(PB_CONFIG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/test/stub")
endif()

add_library(pb STATIC src/pb.c)
add_library(nimaltd::pb ALIAS pb)

target_include_directories(pb PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>)

target_compile_features(pb PUBLIC c_std_11)

if(DEFINED PB_CONFIG_DIR)
    target_include_directories(pb PUBLIC ${PB_CONFIG_DIR})
endif()

if(PB_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
