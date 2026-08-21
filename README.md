# Limit Order Book & Matching Engine

A high-performance **C++20 Limit Order Book (LOB) and order matching engine** designed to model the core matching logic of an electronic exchange.

The engine implements **price-time priority**, order matching, partial fills, order cancellation, best bid/ask tracking, and low-latency data structures. The project also includes dedicated throughput and latency benchmarks to evaluate different internal representations and optimizations.

## 🚀 Highlights

* C++20 implementation
* Price-time priority matching
* Limit order submission
* Partial order fills
* Order cancellation with direct order lookup
* Best bid / best ask tracking
* Fixed price-range representation
* Custom word-based bitset for fast price-level discovery
* Cache-conscious data structures
* Lock-free SPSC ring buffer for producer/consumer experiments
* Dedicated throughput benchmarks
* Dedicated latency benchmarks
* CMake-based build system

## 🏗️ Architecture

The engine maintains separate bid and ask sides of the order book.

Each price level contains a FIFO queue of orders, ensuring that orders at the same price are matched according to **time priority**.

```text
                 Limit Order Book
                       │
          ┌────────────┴────────────┐
          │                         │
       BUY SIDE                  SELL SIDE
          │                         │
   Price → Orders             Price → Orders
          │                         │
   PriceLevel queues         PriceLevel queues
          │                         │
          └────────────┬────────────┘
                       │
                Matching Engine
                       │
                    Trades
```

The current implementation uses:

* `std::array<PriceLevel, RANGE>` for price levels
* A custom `FixedBitset` to track occupied price levels
* `std::list<Order>` to maintain FIFO order queues
* `std::unordered_map` to map order IDs directly to their locations

The direct order-location mapping allows cancellation without searching through the entire book.

## 📊 Matching Logic

The engine follows **price-time priority**:

### Buy orders

Higher bid prices have higher priority.

```text
105 → highest priority
104
103
102
```

### Sell orders

Lower ask prices have higher priority.

```text
101 → highest priority
102
103
104
```

When an incoming order crosses the opposite side of the book, matching begins with the highest-priority resting order.

For example:

```text
ASKS
101 : 100 shares
102 : 200 shares

Incoming BUY
Price: 102
Quantity: 150
```

The engine generates:

```text
100 shares @ 101
 50 shares @ 102
```

The remaining quantity at the second price level stays in the book if applicable.

## ⚙️ Core Data Structures

### Order

Each order contains:

* Order ID
* Side (`Buy` / `Sell`)
* Price in integer ticks
* Quantity
* Timestamp

### Price Level

Each price level contains a FIFO list of orders.

```text
Price Level
     │
     ├── Order 1  ← oldest
     ├── Order 2
     ├── Order 3
     └── Order 4  ← newest
```

The oldest order at a price level is therefore matched first.

### Order Lookup

An `unordered_map` maintains:

```text
Order ID → Order Location
```

This provides direct access to an order for cancellation instead of searching the entire book.

### Occupied Price Levels

The engine maintains custom bitsets for bids and asks.

Instead of scanning every possible price level, the implementation uses word-level bit operations such as:

```cpp
__builtin_ctzll()
__builtin_clzll()
```

to efficiently locate the next occupied price level.

This optimization was introduced after benchmarking showed that a naive array implementation could actually be slower than the original `std::map` implementation.

## 📈 Performance Optimization Journey

A major goal of the project was to **measure performance rather than assume an optimization would help**.

Three implementations were benchmarked using the same deterministic workload of **1,000,000 synthetic orders**.

| Implementation                 |           Throughput |
| ------------------------------ | -------------------: |
| `std::map` baseline            | ~1.8–2.0M orders/sec |
| Flat array + linear scan       |     ~109K orders/sec |
| Flat array + hardware bit-scan |    ~2.79M orders/sec |
| Latest local benchmark         |    ~4.38M orders/sec |

The flat-array implementation initially performed significantly worse than the `std::map` version because finding the next occupied price level required scanning through empty price slots.

The custom word-based bitset solved this problem by allowing the engine to jump directly to the next occupied price level.

### Key result

The hardware bit-scan implementation achieved approximately:

* **25× improvement** over the naive flat-array implementation
* **1.4× improvement** over the measured `std::map` baseline

The latest local benchmark recorded approximately:

```text
1,000,000 orders
0.228442 seconds
≈ 4.38M orders/sec
```

Benchmark results are hardware/compiler dependent and should not be interpreted as universal performance guarantees.

## ⏱️ Latency Benchmark

The project also includes a single-producer/single-consumer benchmark using a lock-free SPSC ring buffer.

The benchmark uses:

* 65,536 ring-buffer slots
* Cache-line-aligned head/tail indices
* Producer/consumer threads
* Warm-up period
* Percentile latency measurements

One recorded run produced:

| Metric  |   Result |
| ------- | -------: |
| p50     |  ~0.4 μs |
| p99     | ~7.07 ms |
| p99.9   | ~8.65 ms |
| Maximum | ~8.83 ms |

The low median latency demonstrates the steady-state performance of the engine and ring buffer. The large tail latency was observed on Windows and is attributed primarily to OS thread scheduling and preemption.

## 🛠️ Technologies

* **C++20**
* **CMake**
* **MinGW-w64 / GCC**
* STL
* `std::array`
* `std::list`
* `std::unordered_map`
* Custom bitset implementation
* Lock-free SPSC ring buffer
* `std::chrono` benchmarking

## 📁 Project Structure

```text
Limit_Order_Book_Engine/
│
├── include/
│   ├── fixed_bitset.hpp
│   ├── order.hpp
│   ├── order_book.hpp
│   ├── price_level.hpp
│   └── spsc_ring_buffer.hpp
│
├── src/
│   ├── main.cpp
│   └── order_book.cpp
│
├── bench/
│   ├── bench_book.cpp
│   └── latency_bench.cpp
│
├── CMakeLists.txt
├── notes.md
└── README.md
```

## 🔧 Requirements

* C++20-compatible compiler
* CMake 3.20+
* MinGW-w64 / GCC on Windows

The development environment used for the recorded benchmarks was:

```text
OS       : Windows
Compiler : GCC 14.3.0 (MinGW-w64)
Build    : CMake + MinGW Makefiles
Standard : C++20
```

## 🔨 Build

Clone the repository:

```bash
git clone https://github.com/harshilkgp/Limit_Order_Book_Engine.git
cd Limit_Order_Book_Engine
```

Create a build directory:

```bash
mkdir build
cd build
```

Configure the project:

```bash
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
```

Build:

```bash
cmake --build . --config Release
```

## ▶️ Run

After building, run the example executable:

### Windows

```bash
.\main.exe
```

The example demonstrates:

1. Resting sell order submission
2. Resting buy order submission
3. Best bid/ask retrieval
4. Aggressive order submission
5. Trade generation

Example:

```text
Best bid: 9999
Best ask: 10001
Trades generated: 1
40 @ 10001 (resting=1, aggressor=3)
```

## 📊 Run Benchmarks

### Throughput benchmark

```bash
.\bench_book.exe
```

### Latency benchmark

```bash
.\latency_bench.exe
```

For meaningful comparisons, use the same compiler configuration and benchmark workload.

## 🧠 What This Project Demonstrates

This project focuses on practical **low-latency systems engineering** rather than simply implementing an order book.

Key engineering concepts explored include:

* Data-structure selection
* Price-time priority
* Cache locality
* Memory access patterns
* O(1)-amortized price-level discovery
* Direct order cancellation
* Lock-free producer/consumer communication
* Throughput benchmarking
* Latency percentile analysis
* Performance regression diagnosis
* Compiler optimization
* Deterministic benchmarking

One of the main lessons from the optimization process was that **using an array does not automatically make a system faster**. The initial flat-array implementation was slower because it still performed a linear search through empty price levels. The performance improvement came from combining the array with efficient occupied-level discovery using a custom bitset and hardware bit-scan operations.

## 🔬 Benchmark Methodology

The benchmark generates synthetic orders using:

* `std::mt19937_64`
* Fixed seed: `42`
* 1,000,000 orders
* Random Buy/Sell side
* Random quantity from 1–100
* Prices distributed around a reference midpoint
* Order generation performed before timing

Using a fixed seed makes comparisons between implementations reproducible.

## 🚧 Future Improvements

Potential future extensions include:

* CPU/core pinning
* Improved real-time scheduling
* Multi-instrument support
* Market orders
* IOC/FOK order types
* Order modification
* Market-data feed integration
* WebSocket market-data interface
* Trade/event logging
* Docker-based deployment
* Persistent trade storage
* More comprehensive unit and property-based testing
* Cross-platform benchmarking
* Hardware performance-counter profiling

## 📚 Learning Goals

This project was built to explore the intersection of:

**C++ Systems Programming × Data Structures × Financial Markets × Low-Latency Engineering**

It provides a practical environment for studying how seemingly small data-structure and memory-access decisions can significantly affect the performance of a trading-system component.

## 👤 Author

**Harshil Jain**

GitHub: https://github.com/harshilkgp

---

⭐ If you found this project useful or interesting, consider starring the repository.
