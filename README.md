# KVAlloc

KVAlloc is a C++23 ML systems engineering project exploring memory management strategies for the key-value (KV) cache used in Large Language Model (LLM) inference.

The objective is to design, implement, and benchmark allocation strategies, evaluating their effects on memory utilization, fragmentation, request admission, and concurrency. The long-term goal is to integrate the memory manager with a real LLM inference pipeline.

## Current implementation

- **Contiguous allocator:** Region-based first-fit allocation with coalescing of adjacent free regions.
- **Paged allocator:** Fixed-size physical blocks with prepare-and-commit allocation and deallocation.
- **Allocator interface:** A common C++ concept supporting compile-time polymorphism through templates.
- **Discrete-event simulator:** Processes request arrivals and completions using a priority queue. Requests are admitted or rejected based on allocation success, and admitted requests release their memory upon completion.
- **Allocator metrics:** Memory utilization for both allocators and internal fragmentation for the paged allocator.
- **Testing:** Allocator and simulator unit tests, event ordering tests, compile-time interface checks, and a configurable recording allocator for testing simulator behavior independently of memory management.

## Simulation model

Workloads consist of requests with unique IDs, arrival times, fixed memory requirements, and fixed durations. The simulator accepts externally generated workloads, allowing identical workloads to be used across allocation strategies for reproducible comparisons.

Events are processed in chronological order. At equal timestamps, completions take precedence over arrivals, with request IDs breaking remaining ties. Requests that cannot be admitted are rejected immediately.

The current implementation models abstract memory units and simulated time steps. It does not yet model token-by-token KV-cache growth, execute LLM inference, or allocate GPU memory. Comparative performance results have not yet been established.

## Build and test

### Requirements

- A compiler with C++23 support
- CMake 3.20 or later

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Use a Debug build when running tests, as the current test suites rely on `assert()`.

## Repository structure

```text
include/KVAlloc/    Allocator interfaces, shared types, and simulator
src/                Allocator implementations and application entry point
tests/              Unit tests and compile-time interface checks
CMakeLists.txt      Build and test configuration
```

## Roadmap

- [x] Implement contiguous and paged memory allocators
- [x] Define a common allocator interface
- [x] Implement and unit-test the discrete-event simulator
- [ ] Integration-test the simulator with both allocators
- [ ] Collect simulation metrics, including admission rates, peak concurrency, and time-weighted memory utilization
- [ ] Implement reproducible randomized workload generation
- [ ] Benchmark allocation strategies across workloads and memory configurations
- [ ] Expand allocator invariant testing
- [ ] Extend the simulator toward realistic LLM inference-serving workloads
- [ ] Integrate the memory manager with a real LLM inference pipeline