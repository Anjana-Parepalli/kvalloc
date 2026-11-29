cmake_minimum_required(VERSION 3.16)

project(KVAlloc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(kvalloc
    src/contiguous_allocator.cpp
    src/paged_allocator.cpp
)

target_include_directories(kvalloc
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(kvalloc_demo
    src/main.cpp
)

target_link_libraries(kvalloc_demo PRIVATE kvalloc)

enable_testing()

add_executable(kvalloc_tests
    tests/test_contiguous_allocator.cpp
    tests/test_paged_allocator.cpp
)

target_link_libraries(kvalloc_tests PRIVATE kvalloc)

add_test(NAME kvalloc_tests COMMAND kvalloc_tests)