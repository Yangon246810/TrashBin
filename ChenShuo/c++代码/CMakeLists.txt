cmake_minimum_required(VERSION 3.10)
project(TrashClassification)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

option(TEST ON)
option(TEST_CAMERA ON)

if(TEST)
    enable_testing()
endif()

add_subdirectory(camera)

# add_executable(main src/main.cpp)