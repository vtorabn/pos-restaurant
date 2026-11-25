cmake_minimum_required(VERSION 3.16)
project(OOP_POS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(FILTER CORE_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

add_library(pos_core STATIC ${CORE_SOURCES})
target_include_directories(pos_core PUBLIC "${CMAKE_SOURCE_DIR}/include")
target_compile_options(pos_core PUBLIC -Wall -Wextra)

add_executable(pos_app src/main.cpp)
target_link_libraries(pos_app PRIVATE pos_core)

enable_testing()

# Dùng chung phần hỗ trợ test, chỉ biên dịch một lần cho toàn bộ 19 chương trình.
add_library(pos_test_support STATIC tests/test_utils.cpp)
target_include_directories(pos_test_support PUBLIC
    "${CMAKE_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/tests"
)
target_link_libraries(pos_test_support PUBLIC pos_core)

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tests/test_*.cpp")
list(FILTER TEST_SOURCES EXCLUDE REGEX ".*/test_utils\\.cpp$")
foreach(TEST_SOURCE ${TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_SOURCE} NAME_WE)
    add_executable(${TEST_NAME} ${TEST_SOURCE})
    target_link_libraries(${TEST_NAME} PRIVATE pos_test_support)
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    set_tests_properties(${TEST_NAME} PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endforeach()
