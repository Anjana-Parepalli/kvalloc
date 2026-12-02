#pragma once

#include "KVAlloc/types.hpp"
#include <cstddef>
#include <concepts>

template <typename T>
concept Allocator = requires(T& object, const T& const_object, RequestID request_id, std::size_t size) {
    { object.allocate(request_id, size) } -> std::same_as<bool>;
    { object.deallocate(request_id) } -> std::same_as<bool>;
    { const_object.get_utilization() } -> std::same_as<double>;
};