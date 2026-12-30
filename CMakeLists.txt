cmake_minimum_required(VERSION 3.14)
project(Tablo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_library(project_warnings INTERFACE)

target_compile_options(project_warnings INTERFACE
  -Wall
  -Wextra
  -Wpedantic
  -Wconversion
  -Wshadow
  -Wsign-conversion
  -Wswitch-enum
  -Wnull-dereference
  -Wno-gnu-zero-variadic-macro-arguments
  -Wno-c2y-extensions
)

add_library(tablo INTERFACE)
target_include_directories(tablo INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_compile_features(tablo INTERFACE cxx_std_20)

add_executable(MyProject)
set_target_properties(MyProject PROPERTIES OUTPUT_NAME prj)

target_sources(MyProject
  PRIVATE
  src/main.cpp
)

target_include_directories(MyProject
  PUBLIC
  include
)

target_link_libraries(MyProject PRIVATE tablo project_warnings)

add_executable(tablo_tests)
set_target_properties(tablo_tests PROPERTIES OUTPUT_NAME tablo_tests)

target_sources(tablo_tests
  PRIVATE
  tests/test_tablo.cpp
)

target_include_directories(tablo_tests PRIVATE tests)
target_link_libraries(tablo_tests PRIVATE tablo project_warnings)

install(TARGETS MyProject
  RUNTIME DESTINATION bin
)

install(FILES include/tablo.hpp DESTINATION include)
