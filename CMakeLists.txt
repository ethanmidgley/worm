cmake_minimum_required(VERSION 3.10)

project(Snake)

find_package(raylib CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)

add_executable(snake src/main.c)

target_link_libraries(snake PRIVATE raylib)
target_link_libraries(snake PRIVATE glfw)
