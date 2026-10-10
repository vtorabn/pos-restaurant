cmake_minimum_required(VERSION 3.16)
project(pos_restaurant LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

# 1) Thư viện lõi (pos_core): gom mọi file .cpp trong src/ trừ main.cpp
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
list(REMOVE_ITEM CORE_SOURCES ${PROJECT_SOURCE_DIR}/src/main.cpp)
add_library(pos_core ${CORE_SOURCES})

target_include_directories(pos_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(pos_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(pos_core PUBLIC /W4)
else()
    target_compile_options(pos_core PUBLIC -Wall -Wextra)
endif()

# 2) Chương trình chính (pos_app)
add_executable(pos_app src/main.cpp)
target_link_libraries(pos_app PRIVATE pos_core)

# 3) Chương trình kiểm thử (pos_tests)
enable_testing()
file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/*.cpp)
add_executable(pos_tests ${TEST_SOURCES})
target_link_libraries(pos_tests PRIVATE pos_core)
add_test(NAME all_tests COMMAND pos_tests)
