cmake_minimum_required(VERSION 3.20)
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
    add_executable(contiguous_allocator_tests tests/test_contiguous_allocator.cpp)
    target_link_libraries(contiguous_allocator_tests PRIVATE kvalloc)
    add_test(NAME contiguous_allocator_tests COMMAND contiguous_allocator_tests)

    add_executable(paged_allocator_tests tests/test_paged_allocator.cpp)
    target_link_libraries(paged_allocator_tests PRIVATE kvalloc)
    add_test(NAME paged_allocator_tests COMMAND paged_allocator_tests)

    add_executable(event_tests tests/test_event.cpp)
    target_link_libraries(event_tests PRIVATE kvalloc)
    add_test(NAME event_tests COMMAND event_tests)

    add_executable(allocator_tests tests/test_allocator.cpp)
    target_link_libraries(allocator_tests PRIVATE kvalloc)
    add_test(NAME allocator_tests COMMAND allocator_tests)

    add_executable(simulator_tests tests/test_simulator.cpp)
    target_link_libraries(simulator_tests PRIVATE kvalloc)
    add_test(NAME simulator_tests COMMAND simulator_tests)

    add_executable(simulator_integration_tests tests/test_simulator_integration.cpp)
    target_link_libraries(simulator_integration_tests PRIVATE kvalloc)
    add_test(NAME simlulator_integration_tests COMMAND simulator_integration_tests)
endif()