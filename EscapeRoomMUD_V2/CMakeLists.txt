cmake_minimum_required(VERSION 3.16)
project(EscapeRoomMUD CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(src)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static")

file(GLOB SOURCES "src/*.cpp" "src/*.h")

add_executable(EscapeRoomMUD ${SOURCES})