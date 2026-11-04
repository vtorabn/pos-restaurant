cmake_minimum_required(VERSION 3.16)
project(OOP_POS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug)
endif()

option(ENABLE_SANITIZERS "Enable AddressSanitizer + UndefinedBehaviorSanitizer (GCC/Clang only)" OFF)

if(MSVC)
  # MSVC needs different warning switches; /utf-8 keeps Vietnamese source literals portable.
  add_compile_options(/W4 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra)
endif()

if(ENABLE_SANITIZERS)
  if(MSVC)
    message(FATAL_ERROR "ENABLE_SANITIZERS uses GCC/Clang flags; disable it with MSVC or use a GCC/Clang toolchain.")
  endif()
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

add_library(pos_core STATIC)
file(GLOB_RECURSE POS_CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(FILTER POS_CORE_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")
target_sources(pos_core PRIVATE ${POS_CORE_SOURCES})
target_include_directories(pos_core PUBLIC "${CMAKE_SOURCE_DIR}/include")

add_executable(pos_app src/main.cpp)
target_link_libraries(pos_app PRIVATE pos_core)

enable_testing()
file(GLOB POS_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tests/test_*.cpp")
foreach(test_src ${POS_TEST_SOURCES})
  get_filename_component(test_name ${test_src} NAME_WE)
  add_executable(${test_name} ${test_src})
  target_link_libraries(${test_name} PRIVATE pos_core)
  
  # The suite uses assert(); keep it enabled even in Release configurations.
  if(MSVC)
    target_compile_options(${test_name} PRIVATE /UNDEBUG)
  else()
    target_compile_options(${test_name} PRIVATE -UNDEBUG)
  endif()
  
  target_compile_definitions(${test_name} PRIVATE
    POS_DATA_DIR="${CMAKE_SOURCE_DIR}/data"
    POS_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/data")
    
  add_test(NAME ${test_name} COMMAND ${test_name})
  # Đặt thư mục làm việc của test luôn trỏ về gốc dự án để đọc các file CSV tương đối
  set_tests_properties(${test_name} PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endforeach()