#include "KVAlloc/simulator.hpp"
#include <cassert>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

enum class OperationType {
    Allocate = 0, 
    Deallocate = 1
};

struct OperationRecord {
    OperationType type;
    RequestID request_id;
    std::optional<std::size_t> memory_size;
    bool result;

    bool operator==(const OperationRecord& other) const = default;
};

class RecordingAllocator {
private:
    std::vector<OperationRecord> operation_history;
    std::unordered_set<RequestID> rejected_requests;
    std::unordered_set<RequestID> failed_deallocations;

public:
    explicit RecordingAllocator(
        std::unordered_set<RequestID> rejected_requests = {}, 
        std::unordered_set<RequestID> failed_deallocations = {}
    ) : rejected_requests(std::move(rejected_requests)), failed_deallocations(std::move(failed_deallocations)) {

    }

    bool allocate(RequestID request_id, std::size_t size) {
        OperationRecord operation_record = {
            .type = OperationType::Allocate, 
            .request_id = request_id, 
            .memory_size = size, 
            .result = true
        };

        if (rejected_requests.contains(request_id)) {
            operation_record.result = false;
        }

        operation_history.push_back(operation_record);

        return operation_record.result;
    }

    bool deallocate(RequestID request_id) {
        OperationRecord operation_record = {
            .type = OperationType::Deallocate, 
            .request_id = request_id, 
            .memory_size = std::nullopt, 
            .result = true
        };

        if (failed_deallocations.contains(request_id)) {
            operation_record.result = false;
        }

        operation_history.push_back(operation_record);

        return operation_record.result;
    }

    double get_utilization() const {
        return 0.0;
    }

    const std::vector<OperationRecord>& get_operation_history() const {
        return operation_history;
    }
};

void test_empty_workload() {
    RecordingAllocator allocator;

    // Class template argument deduction (CTAD) - compiler can deduce the template parameter from the constructor argument
    // No need to write "Simulator<RecordingAllocator> simulator(allocator);"
    Simulator simulator(allocator);

    const std::vector<Request> workload;

    simulator.run(workload);

    assert(allocator.get_operation_history().empty());
}

void test_single_request() {
    RecordingAllocator allocator;
    Simulator simulator(allocator);

    const std::vector<Request> workload{
        {
            .id = 42, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 5
        }
    };

    simulator.run(workload);

    const std::vector<OperationRecord> expected{
        {
            .type = OperationType::Allocate, 
            .request_id = 42, 
            .memory_size = 40, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 42, 
            .memory_size = std::nullopt, 
            .result = true
        }
    };

    assert(allocator.get_operation_history() == expected);
}

void test_rejected_request() {
    RecordingAllocator allocator{{42}};
    Simulator simulator(allocator);

    const std::vector<Request> workload{
        {
            .id = 42, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 5
        }
    };

    simulator.run(workload);

    const std::vector<OperationRecord> expected{
        {
            .type = OperationType::Allocate, 
            .request_id = 42, 
            .memory_size = 40, 
            .result = false
        }
    };

    assert(allocator.get_operation_history() == expected);
}

void test_overlapping_requests() {
    RecordingAllocator allocator;
    Simulator simulator(allocator);

    const std::vector<Request> workload{
        {
            .id = 1, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 10
        }, 
        {
            .id = 2, 
            .arrival_time = 2, 
            .memory_required = 50, 
            .duration = 3
        }, 
        {
            .id = 3, 
            .arrival_time = 4, 
            .memory_required = 20, 
            .duration = 4
        }
    };

    simulator.run(workload);

    const std::vector<OperationRecord> expected{
        {
            .type = OperationType::Allocate, 
            .request_id = 1, 
            .memory_size = 40, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate, 
            .request_id = 2, 
            .memory_size = 50, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate, 
            .request_id = 3, 
            .memory_size = 20, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 2, 
            .memory_size = std::nullopt, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 3, 
            .memory_size = std::nullopt, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 1, 
            .memory_size = std::nullopt, 
            .result = true
        }
    };

    assert(allocator.get_operation_history() == expected);
}

void test_completion_arrival_collision() {
    RecordingAllocator allocator;
    Simulator simulator(allocator);

    const std::vector<Request> workload{
        {
            .id = 1, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 5
        }, 
        {
            .id = 2, 
            .arrival_time = 5, 
            .memory_required = 60, 
            .duration = 3
        }
    };

    simulator.run(workload);

    const std::vector<OperationRecord> expected{
        {
            .type = OperationType::Allocate, 
            .request_id = 1, 
            .memory_size = 40, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 1, 
            .memory_size = std::nullopt, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate, 
            .request_id = 2, 
            .memory_size = 60, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 2, 
            .memory_size = std::nullopt, 
            .result = true
        }
    };

    assert(allocator.get_operation_history() == expected);
}

void test_unsorted_workload() {
    RecordingAllocator allocator{{8}};
    Simulator simulator(allocator);

    const std::vector<Request> workload {
        {
            .id = 107, 
            .arrival_time = 5, 
            .memory_required = 30, 
            .duration = 4
        }, 
        {
            .id = 42, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 5
        }, 
        {
            .id = 8, 
            .arrival_time = 2, 
            .memory_required = 50, 
            .duration = 6
        }
    };

    simulator.run(workload);

    const std::vector<OperationRecord> expected{
        {
            .type = OperationType::Allocate, 
            .request_id = 42, 
            .memory_size = 40, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate, 
            .request_id = 8, 
            .memory_size = 50, 
            .result = false
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 42, 
            .memory_size = std::nullopt, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate, 
            .request_id = 107, 
            .memory_size = 30, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 107, 
            .memory_size = std::nullopt, 
            .result = true
        }
    };

    assert(allocator.get_operation_history() == expected);
}

void test_simultaneous_arrivals() {
    RecordingAllocator allocator;
    Simulator simulator(allocator);

    const std::vector<Request> workload{
        {
            .id = 30, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 5
        }, 
        {
            .id = 10, 
            .arrival_time = 0, 
            .memory_required = 20, 
            .duration = 3
        }, 
        {
            .id = 20, 
            .arrival_time = 0, 
            .memory_required = 30, 
            .duration = 4
        }
    };

    simulator.run(workload);

    const std::vector<OperationRecord> expected{
        {
            .type = OperationType::Allocate,
            .request_id = 10, 
            .memory_size = 20, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate,
            .request_id = 20, 
            .memory_size = 30, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate,
            .request_id = 30, 
            .memory_size = 40, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate,
            .request_id = 10, 
            .memory_size = std::nullopt, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate,
            .request_id = 20, 
            .memory_size = std::nullopt, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate,
            .request_id = 30, 
            .memory_size = std::nullopt, 
            .result = true
        }
    };

    assert(allocator.get_operation_history() == expected);
}

void test_simultaneous_completions() {
    RecordingAllocator allocator;
    Simulator simulator(allocator);

    const std::vector<Request> workload{
        {
            .id = 30, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 6
        }, 
        {
            .id = 20, 
            .arrival_time = 1, 
            .memory_required = 30, 
            .duration = 5
        }, 
        {
            .id = 10, 
            .arrival_time = 2, 
            .memory_required = 20, 
            .duration = 4
        }
    };

    simulator.run(workload);

    const std::vector<OperationRecord> expected{
        {
            .type = OperationType::Allocate,
            .request_id = 30, 
            .memory_size = 40, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate,
            .request_id = 20, 
            .memory_size = 30, 
            .result = true
        }, 
        {
            .type = OperationType::Allocate,
            .request_id = 10, 
            .memory_size = 20, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate,
            .request_id = 10, 
            .memory_size = std::nullopt, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate,
            .request_id = 20, 
            .memory_size = std::nullopt, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate,
            .request_id = 30, 
            .memory_size = std::nullopt, 
            .result = true
        }
    };

    assert(allocator.get_operation_history() == expected);
}

void test_forced_deallocation() {
    RecordingAllocator allocator({}, {42});
    Simulator simulator(allocator);

    const std::vector<Request> workload{
        {
            .id = 42, 
            .arrival_time = 0, 
            .memory_required = 40, 
            .duration = 5
        }
    };

    // Check that a logic error was thrown
    bool exception_thrown = false;

    try {
        simulator.run(workload);
    } catch (const std::logic_error&) {
        exception_thrown = true;
    }

    assert(exception_thrown);

    // After that, check that the results match expectations
    const std::vector<OperationRecord> expected{
        {
            .type = OperationType::Allocate, 
            .request_id = 42, 
            .memory_size = 40, 
            .result = true
        }, 
        {
            .type = OperationType::Deallocate, 
            .request_id = 42, 
            .memory_size = std::nullopt, 
            .result = false
        }
    };

    assert(allocator.get_operation_history() == expected);
}

int main() {
    static_assert(Allocator<RecordingAllocator>);

    test_empty_workload();
    test_single_request();
    test_rejected_request();
    test_overlapping_requests();
    test_completion_arrival_collision();
    test_unsorted_workload();
    test_simultaneous_arrivals();
    test_simultaneous_completions();
    test_forced_deallocation();

    std::cout << "All simulator tests passed!" << std::endl;

    return 0;
}