cmake_minimum_required(VERSION 3.15)

project(PoolAlloc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_executable(poolalloc
    test.cpp
    threadcache.cpp
    centralcache.cpp
    common.h
    objectpool.h
    concurrentalloc.h
    threadcache.h
    centralcache.h
)

target_include_directories(poolalloc PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(poolalloc PRIVATE
    Threads::Threads
)

if(MSVC)
    target_compile_options(poolalloc PRIVATE /W4)
else()
    target_compile_options(poolalloc PRIVATE -Wall -Wextra -Wpedantic)
endif()
