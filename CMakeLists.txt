cmake_minimum_required(VERSION 3.10)

project(Worm)

find_package(raylib CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)

add_executable(worm src/main.c)

target_link_libraries(worm PRIVATE raylib)
target_link_libraries(worm PRIVATE glfw)
