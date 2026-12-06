cmake_minimum_required(VERSION 3.10)
project(kurs_server CXX)

message(STATUS "OS: ${CMAKE_SYSTEM}")
message(STATUS "CMAKE: ${CMAKE_VERSION}")

add_library(api SHARED src/api.cc)
add_library(db SHARED src/db.cc)
target_link_libraries(db mysqlclient)

add_executable(${PROJECT_NAME} src/main.cc)
target_link_libraries(${PROJECT_NAME} api db)


