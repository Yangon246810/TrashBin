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
option(TEST_SERIAL ON)
option(TEST_MAIN ON)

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

file(GLOB main_source "${CMAKE_CURRENT_SOURCE_DIR}/src/*")
add_executable(main ${main_source})
# foreach(subdir ${subdirs})
#     target_include_directories(main ${subdir}/include)
# endforeach()
target_include_directories(main ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(main PUBLIC camera classifier serial)
install(TARGETS main DESTINATION ${CMAKE_SOURCE_DIR}/install/exe)

if(TEST)
    if(TEST_MAIN)
        add_executable(test_main test/test.cpp)
        # target_include_directories(test_main PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include) 这句可省
        target_link_libraries(test_main PUBLIC camera classifier serial)
        add_test(NAME test_main COMMAND test_main)
        install(TARGETS test_main DESTINATION ${CMAKE_SOURCE_DIR}/install/test)
    endif()
endif()
