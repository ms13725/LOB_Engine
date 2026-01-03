# High-Frequency Limit Order Book (LOB) Engine

A low-latency Limit Order Book engine written in C++20, designed for High-Frequency Trading (HFT) simulations.

## Performance
- **Latency:** < 1.8 microseconds (Tick-to-Trade)
- **Architecture:** Lock-Free Ring Buffer (Single-Producer/Single-Consumer)
- **Memory:** Custom Object Pool with 0 dynamic allocations on the hot path.

## Requirements
- C++20 Compiler (GCC/Clang/MSVC)
- CMake 3.20+
- Python 3.x (for verification scripts)

## How to Build
```bash
mkdir build && cd build
cmake ..
make
