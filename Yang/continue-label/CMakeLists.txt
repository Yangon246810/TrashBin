cmake_minimum_required(VERSION 3.10.0)
project(easylabel)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(Opencv_DIR  "Y:\\Program Files\\VS\\opencv\\opencv\\build")
find_package(Opencv REQUIRED)


include_directories(${OpenCV_INCLUDE_DIRS})

include_directories(${CMAKE_SOURCE_DIR}/src)

add_executable(easylabel test.cpp src/continueLabel.cpp)

target_link_libraries(easylabel ${OpenCV_LIBS})
