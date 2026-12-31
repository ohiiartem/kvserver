cmake_minimum_required(VERSION 3.16)
project(kvserver LANGUAGES CXX)

enable_testing()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(KV_ENABLE_TSAN "Build with ThreadSanitizer" OFF)

if(KV_ENABLE_TSAN)
    add_compile_options(-fsanitize=thread -g)
    add_link_options(-fsanitize=thread)
endif()

include(FetchContent)

FetchContent_Declare (
googletest 
GIT_REPOSITORY https://github.com/google/googletest.git
GIT_TAG v1.17.0
)

FetchContent_MakeAvailable(googletest)
find_package(Threads REQUIRED)

add_library(kv_core 
    src/core.cpp
    src/server.cpp
    src/file_descriptor.cpp
    src/sharded_map.cpp
    src/protocol.cpp
    src/executor.cpp
)

target_include_directories(kv_core PUBLIC include)

target_link_libraries(kv_core PUBLIC Threads::Threads)

add_executable(kvserver src/main.cpp)
target_link_libraries(kvserver PRIVATE kv_core)

add_executable(kv_tests 
    tests/version_test.cpp
    tests/file_descriptor_test.cpp
    tests/task_queue_test.cpp
    tests/thread_pool_test.cpp
    tests/sharded_map_test.cpp
    tests/protocol_test.cpp
    tests/executor_test.cpp
)

target_link_libraries(kv_tests PRIVATE kv_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(kv_tests)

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

target_compile_options(kv_tests PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
