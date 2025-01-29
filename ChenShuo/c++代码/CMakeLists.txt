cmake_minimum_required(VERSION 3.18) # 3.8开始支持cuda
set(CMAKE_CXX_STANDARD 17) # 有印象的最新特性是用到了17，最好这里写20
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CUDA_COMPILER "/usr/local/cuda-12/bin/nvcc")
set(CMAKE_CUDA_HOST_COMPILER "/usr/bin/g++")
set(CMAKE_CUDA_ARCHITECTURES 86) # 50: Maxwell 80: Ampere
set(CMAKE_CUDA_SEPARABLE_COMPILATION ON)

# set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0") # 生成调试信息，禁止优化
set(CMAKE_BUILD_TYPE "Debug") # 构建类型debug

project(TrashClassification LANGUAGES CUDA CXX)

option(TEST ON)
option(TEST_CAMERA ON)
option(TEST_CLASSIFIER ON)

find_package(OpenCV REQUIRED)

if(TEST)
    enable_testing()
endif()

file(GLOB subdirs LIST_DIRECTORIES true "./*")
foreach(subdir ${subdirs})
    if(EXISTS ${subdir}/CMakeLists.txt)
        add_subdirectory(${subdir})
    endif()
endforeach()

# add_executable(main src/main.cpp)