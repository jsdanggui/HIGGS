cmake_minimum_required(VERSION 3.16.3)
project(HIGGS)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(main src/main.cpp)

file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/result)