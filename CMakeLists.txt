cmake_minimum_required(VERSION 3.10)
project(kurs_server CXX)
set(SOURCE src/main.cc)

message(STATUS "OS: ${CMAKE_SYSTEM}")
message(STATUS "CMAKE: ${CMAKE_VERSION}")
add_executable(${PROJECT_NAME} ${SOURCE})

