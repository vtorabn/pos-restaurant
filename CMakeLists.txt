cmake_minimum_required(VERSION 3.12)
project(OOP_POS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

file(GLOB CORE_SRC CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(FILTER CORE_SRC EXCLUDE REGEX "/main\\.cpp$")

add_library(pos_core STATIC ${CORE_SRC})
target_include_directories(pos_core PUBLIC include)

if(MSVC)
    target_compile_options(pos_core PUBLIC /utf-8)
else()
    target_compile_options(pos_core PUBLIC -Wall -Wextra)
endif()

add_executable(pos_app src/main.cpp)
target_link_libraries(pos_app pos_core)

add_executable(pos_test test/test_pos.cpp)
target_link_libraries(pos_test pos_core)

enable_testing()
add_test(NAME pos_test COMMAND pos_test)
set_tests_properties(pos_test PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
