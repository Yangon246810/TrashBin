set(HIK_MVS_PATH /opt/MVS)

add_library(camera src/camera.cpp)

target_include_directories(camera PUBLIC ${HIK_MVS_PATH}/include ${OpenCV_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(NANO OR ORIN_NANO)
    target_link_directories(camera PUBLIC ${HIK_MVS_PATH}/lib/aarch64/)
else()
    target_link_directories(camera PUBLIC ${HIK_MVS_PATH}/lib/64)
endif()
target_link_libraries(camera PUBLIC MvCameraControl ${OpenCV_LIBS})

install(TARGETS camera DESTINATION ${CMAKE_SOURCE_DIR}/install/lib)

if(TEST)
    if(TEST_CAMERA)
        add_executable(test_camera test/test.cpp)
        # target_include_directories(test_camera PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include) 这句可省
        target_link_libraries(test_camera PUBLIC camera)
        add_test(NAME test_camera COMMAND test_camera)
        install(TARGETS test_camera DESTINATION ${CMAKE_SOURCE_DIR}/install/test)
    endif()
endif()

message("build module camera succeed!")
