cmake_minimum_required(VERSION 3.16)
project(KVAlloc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(kvalloc
    src/contiguous_allocator.cpp
    src/paged_allocator.cpp
)
target_include_directories(kvalloc PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_contiguous_allocator tests/test_contiguous_allocator.cpp)
    target_link_libraries(test_contiguous_allocator PRIVATE kvalloc)
    add_test(NAME ContiguousAllocator COMMAND test_contiguous_allocator)

    add_executable(test_paged_allocator tests/test_paged_allocator.cpp)
    target_link_libraries(test_paged_allocator PRIVATE kvalloc)
    add_test(NAME PagedAllocator COMMAND test_paged_allocator)

    add_executable(event_tests tests/test_event.cpp)
    target_link_libraries(event_tests PRIVATE kvalloc)
    add_test(NAME event_tests COMMAND event_tests)
endif()