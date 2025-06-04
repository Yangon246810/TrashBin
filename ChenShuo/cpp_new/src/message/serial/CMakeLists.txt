file(GLOB source "${CMAKE_CURRENT_SOURCE_DIR}/src/*")
add_library(serial ${source})

target_include_directories(serial PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
# install(TARGETS serial DESTINATION ${CMAKE_SOURCE_DIR}/install/lib)

if(TEST)
    if(TEST_SERIAL)
        add_executable(test_serial test/test.cpp)
        # target_include_directories(test_serial PUBLIC ${OpenCV_INCLUDE_DIRS}  ${CMAKE_CURRENT_SOURCE_DIR}/include) 这句可省
        target_link_libraries(test_serial PUBLIC serial)
        add_test(NAME test_serial COMMAND test_serial)
        # install(TARGETS test_serial DESTINATION ${CMAKE_SOURCE_DIR}/install/test)
    endif()
endif()

message("build module serial succeed!")