cmake_minimum_required(VERSION 3.16) # 3.8开始支持cuda，建议3.20以上，不然可能报兼容error

set(CMAKE_CXX_STANDARD 17) # 有印象的最新特性是用到了17
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NANO)
    set(CMAKE_CUDA_COMPILER "/usr/local/cuda-10/bin/nvcc")
    set(CMAKE_CUDA_HOST_COMPILER "/usr/bin/g++-8")
    set(CMAKE_CUDA_ARCHITECTURES 50)
else()
    set(CMAKE_CUDA_COMPILER "/usr/local/cuda-12/bin/nvcc")
    set(CMAKE_CUDA_HOST_COMPILER "/usr/bin/g++-11")
    set(CMAKE_CUDA_ARCHITECTURES 80) # 50: Maxwell 80: Ampere
endif()
set(CMAKE_CUDA_SEPARABLE_COMPILATION ON)

set(CMAKE_C_COMPILER "/usr/bin/gcc-11")
set(CMAKE_CXX_COMPILER "/usr/bin/g++-11")

project(TrashClassification LANGUAGES CUDA CXX)
set(CMAKE_BUILD_TYPE "Debug") # 构建类型debug
# set(CMAKE_BUILD_TYPE "Release") # 构建类型Release

option(NANO OFF)
option(ORIN_NANO ON)

option(RUNTIME OFF)
option(FEEDBACK OFF)
option(SHOW_DETAILS ON)

option(TEST OFF)
option(TEST_CAMERA ON)
option(TEST_CLASSIFIER ON)
option(TEST_SERIAL ON)
option(TEST_TRASHBIN ON)

option(INT8 ON)
option(FP16 OFF)

if(NANO AND ORIN_NANO)
    message(FATAL_ERROR "不能同时打开NANO和ORIN_NANO选项！")
endif()

if(INT8 AND FP16)
    message(FATAL_ERROR "不能同时使用INT8和FP16精度！")
endif()

find_package(OpenCV REQUIRED)
message("find OpenCV VERISION " ${OpenCV_VERSION})

if(NANO)
    add_compile_definitions(NANO)
endif()

if(ORIN_NANO)
    add_compile_definitions(ORIN_NANO)
    add_compile_definitions(INT8)
endif()

if(RUNTIME)
else()
    add_compile_definitions(TRASHBIN_DEBUG)
endif()

if(FEEDBACK)
    add_compile_definitions(FEEDBACK)
endif()

if(SHOW_DETAILS)
    add_compile_definitions(SHOW_DETAILS)
endif()

if(TEST)
    enable_testing()
endif()

file(GLOB subdirs LIST_DIRECTORIES true "./*")
foreach(subdir ${subdirs})
    if(EXISTS ${subdir}/CMakeLists.txt)
        add_subdirectory(${subdir})
    endif()
endforeach()

add_executable(main ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
target_include_directories(main PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(main PUBLIC trashbin)
install(TARGETS main DESTINATION ${CMAKE_SOURCE_DIR}/install/exe)

message("build add_executable main succeed!")
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/ref/model.engine
    ${CMAKE_CURRENT_SOURCE_DIR}/ref/labels.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/ref/standby.avi
    ${CMAKE_CURRENT_SOURCE_DIR}/ref/param.yml
    DESTINATION ${CMAKE_SOURCE_DIR}/install/src)
