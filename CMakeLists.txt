cmake_minimum_required(VERSION 4.1)
project(cpong LANGUAGES C)

set(CMAKE_C_STANDARD 11)

add_executable(cpong
	src/main.c
)

find_package(SDL2 CONFIG REQUIRED)

target_link_libraries(cpong PRIVATE SDL2::SDL2 m)
