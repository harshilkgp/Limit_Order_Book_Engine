# High-Performance Limit Order Book Engine

[![Checks](https://github.com/harshilkgp/Limit_Order_Book_Engine/actions/workflows/checks.yml/badge.svg)](https://github.com/harshilkgp/Limit_Order_Book_Engine/actions/workflows/checks.yml)

A C++20 in-memory matching engine with price–time priority, a bounded integer-price grid, bit-scan price discovery and an SPSC order-feed benchmark.

## Design

- Separate bid/ask arrays for 10,000 tick levels (5,000–14,999), with FIFO lists at each price.
- Occupancy bitsets skip empty levels using word-level bit scans; finding the next level can still scan multiple words.
- Order-ID lookup stores list iterators for average constant-time lookup and constant-time list removal during cancellation.
- A cache-aligned single-producer/single-consumer ring uses acquire/release ordering and 65,536 storage slots (65,535 usable entries).

The engine assumes unique live order IDs and valid nonzero quantities. It supports limit-order matching and cancellation; it does not implement production exchange gateways, persistence, a risk system or an independently exposed market-order API. `OrderType` declarations are not evidence of implemented order types.

## Build and check

Requires CMake 3.20+ and a C++20 GCC/Clang compiler; MSVC uses standard C++20 bit scans in this portfolio version.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

On Windows with MinGW/Ninja, add `-G Ninja` to the configure command. For Visual Studio, executable paths include `Release/`.

```bash
./build/main
./build/bench_book
./build/latency_bench
```

`-DLOB_NATIVE=ON` enables CPU-specific tuning for the matching library on GCC/Clang; resulting binaries should not be treated as portable.

## Recorded performance

The original [experiment notes](notes.md) record **4.38 million submitted orders/second** over a one-million-order synthetic stream, compared with an earlier 1.96 million/second baseline (about 2.2×). These are historical local measurements, not fresh benchmark results from CI or a hardware-independent guarantee.

The paced producer/consumer benchmark used a target 2 million orders/second and discarded 10,000 warm-up observations. Its saved 990,000-sample run reported:

| Quantile | Enqueue-to-processing latency |
|---|---:|
| Median | 0.4 µs |
| p99 | 7,068.8 µs |
| p99.9 | 8,652.2 µs |
| Maximum | 8,831.3 µs |

A recent Windows functional run reported a **38.9 ms median** during concurrent portfolio work; it did not reproduce the historical 0.4 µs median. See the [latest verification record](docs/VALIDATION.md) for its full sample counts and timings.

Tail spikes matter: quoting only the median hides substantial delays. The notes discuss Windows scheduling as a possible contributor; no scheduler trace is included to establish causation. The throughput generator measures submissions, not an independently validated exchange message mix. Record CPU, OS, compiler, flags and workload when making new comparisons.

## Layout

| Path | Purpose |
|---|---|
| `include/`, `src/` | Orders, FIFO levels, bitset, matching and cancellation |
| `include/spsc_ring_buffer.hpp` | Bounded SPSC queue |
| `bench/` | Synthetic throughput and paced latency workloads |
| `tests/lob_checks.cpp` | Matching, FIFO, partial fills, cancellation, boundaries and queue checks |
| `notes.md` | Original optimization decisions and console measurements |

The portfolio update adds portable build settings and regression checks, and fixes a shutdown race in which the latency consumer could discard an item during its final queue recheck. The benchmark now verifies its measured sample count. Source is provided under the existing [MIT license](LICENSE).
