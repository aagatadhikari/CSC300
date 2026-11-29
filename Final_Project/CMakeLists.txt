# Maze Runner - CMake build (works with Visual Studio, CLion, VS Code, or the command line)
#
#   cmake -S . -B build
#   cmake --build build --config Release
#   build/maze_runner        (Windows: build\Release\maze_runner.exe)
#   build/run_tests          (Windows: build\Release\run_tests.exe)

cmake_minimum_required(VERSION 3.10)
project(MazeRunner CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

file(GLOB CORE_SOURCES
  src/ds/*.cpp src/core/*.cpp src/game/*.cpp src/ui/*.cpp src/bench/*.cpp)

# Everything except main() goes in one library shared by the program and the tests.
add_library(maze_core STATIC ${CORE_SOURCES})
target_include_directories(maze_core PUBLIC src)
if(MSVC)
  target_compile_options(maze_core PUBLIC /W4 /utf-8)
else()
  target_compile_options(maze_core PUBLIC -Wall -Wextra -pedantic)
endif()

add_executable(maze_runner src/main.cpp)
target_link_libraries(maze_runner PRIVATE maze_core)

file(GLOB TEST_SOURCES tests/*.cpp)
add_executable(run_tests ${TEST_SOURCES})
target_link_libraries(run_tests PRIVATE maze_core)

enable_testing()
add_test(NAME unit_tests COMMAND run_tests)
