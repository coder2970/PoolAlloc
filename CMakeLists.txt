cmake_minimum_required(VERSION 3.15)

project(PoolAlloc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(poolalloc
    test.cpp
    threadcache.cpp
)

target_include_directories(poolalloc PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
