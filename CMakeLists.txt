cmake_minimum_required(VERSION 3.16)
project(kvserver LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(kv_core 
    src/core.cpp
)

target_include_directories(kv_core PUBLIC include)

add_executable(kvserver src/main.cpp)
target_link_libraries(kvserver PRIVATE kv_core)

target_compile_options(kv_core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_compile_options(kvserver PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)