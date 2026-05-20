# Segregated Free-List Memory Allocator

A complete and robust segregated free-list memory allocator built in C for x86-64 Linux architectures.

## Architecture
- Uses `sbrk()` for dynamic heap expansion.
- Implements 8 discrete size classes for the segregated lists to speed up allocations.
- Employs a **first-fit** search strategy along with a **LIFO** block insertion policy.
- Features immediate boundary-tag coalescing (both left and right blocks) to reduce external fragmentation.

## Build and Run Instructions

To compile the project with standard optimization and debug symbols:
```bash
make
```

To run the basic functionality and stress test benchmarking against standard glibc `malloc`:
```bash
./mm_test
```

To run through Valgrind to prove zero memory leaks or segmentation faults:
```bash
make valgrind
```

To clean up all generated object files and executables:
```bash
make clean
```
