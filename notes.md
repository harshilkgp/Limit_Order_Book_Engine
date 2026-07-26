# LOB Engine — Build Notes

## Environment
- OS: Windows
- Compiler: GCC 14.3.0 (MinGW-w64, winlibs build, UCRT runtime, POSIX threads)
- Build system: CMake + MinGW Makefiles generator
- Build type: Release (`-O3 -march=native -DNDEBUG`)

## Benchmark methodology
- Harness: `bench/bench_book.cpp`
- Order generation is done *before* timing starts (not included in the measured window)
- RNG: `std::mt19937_64`, fixed seed `42` — same synthetic order sequence every run, for apples-to-apples comparisons across engine versions
- Price distribution: uniform, ±5000 ticks around a reference mid of 10000
- Quantity distribution: uniform, 1–100
- Side: uniform random Buy/Sell
- Order count: 1,000,000
- Timer: `std::chrono::steady_clock`

## Results log

### Baseline — `std::map`-based engine
- Date: 2026-07-25
- Structure: `std::map<int32_t, PriceLevel, std::greater<int32_t>>` (bids), `std::map<int32_t, PriceLevel>` (asks)
- Cancel lookup: `std::unordered_map<uint64_t, OrderLocation>`
- **Result: 1,000,000 orders in 0.5516 sec → ~1.81M orders/sec**
- Note: exceeds the plan's reference baseline (0.8M/sec) — attributable to hardware/compiler differences from whatever machine the plan's numbers came from. This is our own honest number, not a reproduction of someone else's.

### Flat-array + bitset rewrite — *(pending)*
- Structure: `std::array<PriceLevel, RANGE>` + `std::bitset<RANGE>` for non-empty tracking
- Result: TBD
- Speedup vs. baseline: TBD

## Build issues encountered (for reference)
- Old MinGW install (`C:\MinGW`, GCC 6.3.0) did not support C++20 — required installing MinGW-w64 (winlibs, GCC 14.3.0) and fixing system PATH
- `ld.exe: undefined reference to WinMain` — caused by `bench_book.cpp` lacking a `main()` function; fixed by writing the actual benchmark harness
- Ternary operator across `bids_`/`asks_` failed to compile — the two maps have different C++ types due to differing comparators (`std::greater<int32_t>` vs default `std::less<int32_t>`); resolved with explicit if/else branching instead of a shared reference

## Next steps (per implementation plan)
1. [x] `std::map` baseline engine — built, verified correct via smoke test, benchmarked
2. [ ] Flat-array + bitset rewrite (Hour 9–14)
3. [ ] SPSC ring buffer + 3-process pipeline (Hour 4–10 of Day 2 in original plan)
4. [ ] Core pinning + benchmark pipeline latency
5. [ ] Minimal WebSocket visualization
6. [ ] Docker + Postgres logging


### Flat-array + bitset rewrite (linear scan) — 2026-07-25
- Structure: std::array<PriceLevel, 10000> + std::bitset<10000> for occupancy
- Best-price/matching scan: linear, index-by-index (no hardware bit-scan yet)
- Result: 1,000,000 orders in 9.130 sec → ~109,533 orders/sec
- Slower than std::map baseline (1.81M/sec) by ~16x
- Root cause: matching loop walks every index up to the target price,
  even when empty, instead of jumping directly to the next occupied slot.
  The array gives O(1) *access*, but the scan for "next occupied price"
  is still O(RANGE) in the worst case — the bitset's value isn't
  realized without a hardware bit-scan to skip empty runs.
- Next: replace linear scan with __builtin_ctzll/__builtin_clzll based
  jump-to-next-set-bit, to get genuine O(1)-per-match behavior.

  ### Flat-array + bitset rewrite (hardware bit-scan) — 2026-07-25
- Structure: std::array<PriceLevel, 10000> + FixedBitset (custom, word-based)
  using __builtin_ctzll/__builtin_clzll for O(1)-amortized jump-to-next-occupied
- Result: 1,000,000 orders in 0.3587 sec → ~2,788,050 orders/sec
- vs. std::map baseline (1.96M/sec): ~1.4x faster
- vs. flat-array linear-scan version (109K/sec): ~25x faster
- Key lesson: the array alone didn't help — the win came from replacing the
  O(n) "next occupied slot" scan with genuine O(1)-amortized hardware bit-scan.