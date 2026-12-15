cmake_minimum_required(VERSION 3.16)

# For a CMake project that does not use libnima. In your CMakeLists.txt:
#
#   add_subdirectory(pb)
#   target_link_libraries(${CMAKE_PROJECT_NAME} nimaltd::pb)
#
# INTERFACE on purpose, the same kind of target libnima writes: pb.c is
# compiled as part of your own target, so it finds main.h and the HAL with your
# include paths and defines. The host tests are a project of their own, in test/.

add_library(pb_lib INTERFACE)
add_library(nimaltd::pb ALIAS pb_lib)

target_sources(pb_lib INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src/pb.c)
target_include_directories(pb_lib INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(pb_lib INTERFACE c_std_11)
