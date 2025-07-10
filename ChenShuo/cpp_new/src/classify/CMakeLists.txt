cmake_minimum_required(VERSION 3.16)

option(NANO "Build for Jetson Nano" OFF)
option(INT8 "Enable INT8 precision" ON)
option(FP16 "Enable FP16 precision" OFF)

if(NANO)
    set(CMAKE_CUDA_COMPILER "/usr/local/cuda-10/bin/nvcc")
    set(CMAKE_CUDA_HOST_COMPILER "/usr/bin/g++-8")
    set(CMAKE_CUDA_ARCHITECTURES 50)
else()
    set(CMAKE_CUDA_COMPILER "/usr/local/cuda-12/bin/nvcc")
    set(CMAKE_CUDA_HOST_COMPILER "/usr/bin/g++-11")
    set(CMAKE_CUDA_ARCHITECTURES 80) # 50: Maxwell 80: Ampere
endif()

project(classify LANGUAGES CUDA CXX)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(interface REQUIRED)
find_package(realsense2_camera_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/classifier)

add_executable(classify_node
  src/main.cpp
  src/classify.cpp
)

target_include_directories(classify_node PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
  ${OpenCV_INCLUDE_DIRS}
  ${cv_bridge_INCLUDE_DIRS}
)

target_link_libraries(classify_node classifier)

ament_target_dependencies(classify_node
  cv_bridge
  rclcpp
  std_msgs
  std_srvs
  interface
  realsense2_camera_msgs
)

install(TARGETS classify_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include/
)

install(
  DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
