cmake_minimum_required(VERSION 3.20)

project(pc_watchdog_test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(pc_watchdog_test
  main.cpp
  serial_nano.cpp
  config.cpp
)

target_compile_options(pc_watchdog_test PRIVATE -Wall -Wextra -Wpedantic)
