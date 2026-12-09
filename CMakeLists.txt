cmake_minimum_required(VERSION 4.3)
project(Flappy C)

add_subdirectory(vendored/raylib EXCLUDE_FROM_ALL)
set(CMAKE_C_STANDARD 11)

add_executable(Flappy main.c)

target_link_libraries(Flappy PRIVATE raylib)

target_include_directories(Flappy PRIVATE vendored/raylib/src)