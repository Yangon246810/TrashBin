
if(NANO)
else()
    find_package(CUDAToolkit REQUIRED)
endif()

set(TENSORRT_PATH /usr/include/x86_64-linux-gnu/)

file(GLOB source "${CMAKE_CURRENT_SOURCE_DIR}/src/*")
add_library(classifier ${source})

if(NANO)
    target_include_directories(classifier PUBLIC ${OpenCV_INCLUDE_DIRS} ${TENSORRT_PATH} ${CUDA_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_directories(classifier PUBLIC ${TENSORRT_PATH})
    target_link_libraries(classifier PUBLIC ${OpenCV_LIBS} nvinfer nvonnxparser ${CUDA_LIBRARIES})
else()
    target_include_directories(classifier PUBLIC ${OpenCV_INCLUDE_DIRS} ${TENSORRT_PATH} ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_directories(classifier PUBLIC ${TENSORRT_PATH})
    target_link_libraries(classifier PUBLIC ${OpenCV_LIBS} nvinfer nvonnxparser CUDA::cudart)
endif()

if(INT8)
    add_compile_definitions(INT8)
    message(STATUS "启用INT8精度")
elseif(FP16)
    add_compile_definitions(FP16)
    message(STATUS "启用FP16精度")
endif()

# install(TARGETS classifier DESTINATION ${CMAKE_SOURCE_DIR}/install/lib)

if(TEST)
    if(TEST_CLASSIFIER)
        add_executable(test_classifier test/test.cpp)
        # target_include_directories(test_classifier PUBLIC ${OpenCV_INCLUDE_DIRS}  ${CMAKE_CURRENT_SOURCE_DIR}/include) 这句可省
        target_link_libraries(test_classifier PUBLIC classifier)
        add_test(NAME test_classifier COMMAND test_classifier)
        # install(TARGETS test_classifier DESTINATION ${CMAKE_SOURCE_DIR}/install/test)
    endif()
endif()

message("build module classifier succeed!")
