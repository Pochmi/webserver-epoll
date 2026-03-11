cmake_minimum_required(VERSION 3.10)
project(webserver)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(webserver
    src/main.cc
    src/webserver.cc
)

target_include_directories(webserver PRIVATE src)
