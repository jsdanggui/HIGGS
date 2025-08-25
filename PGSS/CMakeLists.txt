# version 
cmake_minimum_required(VERSION 3.16.3)

# project name
project(PGSS_baseline)

# set C++ standard
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)
# set source files
set(SOURCES
    src/main.cpp
)
# set executable file 
add_executable(PGSS_test ${SOURCES})
# set header files
target_include_directories(PGSS_test PUBLIC
    ${PROJECT_SOURCE_DIR}/headers
)
# create build/result
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/result)