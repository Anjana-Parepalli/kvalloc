# KVAlloc #

KVAlloc is a C++ systems engineering project exploring efficient KV cache memory management for Large Language Model (LLM) inference.

The project currently implements a contiguous memory allocator and a paged memory allocator. It also includes the test suites for both of these allocators.

The next stages will introduce workload simulation and benchmarking to evaluate memory fragmentation and the capacity for concurrent requests. The long-term goal is integration with a real LLM inference pipeline.