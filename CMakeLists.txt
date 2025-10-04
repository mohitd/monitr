cmake_minimum_required(VERSION 3.25)
project(monitr LANGUAGES CXX)

add_executable(${PROJECT_NAME} main.cpp)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_library(monitor_cpu SHARED monitor_cpu.cpp)
target_compile_features(monitor_cpu PRIVATE cxx_std_20)

add_library(monitor_ram SHARED monitor_ram.cpp)
target_compile_features(monitor_ram PRIVATE cxx_std_20)

add_library(monitor_cpu_temp SHARED monitor_cpu_temp.cpp)
target_compile_features(monitor_cpu_temp PRIVATE cxx_std_20)

add_library(monitor_uptime SHARED monitor_uptime.cpp)
target_compile_features(monitor_uptime PRIVATE cxx_std_20)
