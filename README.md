# KVAlloc #

KVAlloc is a C++ systems engineering project exploring efficient KV cache memory management for Large Language Model (LLM) inference.

The project currently implements a region-based contiguous memory allocator with first-fit allocation, deallocation, free-region coalescing, and memory utilization tracking.

The next stages will introduce paged allocation, workload simulation, and benchmarking to evaluate memory fragmentation and the capacity for concurrent requests. The long-term goal is integration with a real LLM inference pipeline.