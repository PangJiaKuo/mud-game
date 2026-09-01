cmake_minimum_required(VERSION 3.16)
project(EscapeRoomMUD CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXE_LINKER_FLAGS "-static")

include_directories(src)

file(GLOB SOURCES "src/*.cpp" "src/*.h")

add_executable(EscapeRoomMUD ${SOURCES})