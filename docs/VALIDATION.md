# Portfolio verification — December 13, 2026

Built locally with CMake, Ninja and MinGW GCC 14.3.0 in Release mode on Windows. The matching, FIFO, partial-fill, cancellation, price-boundary, bitset and queue checks passed.

The latency executable completed all 1,000,000 orders, with 990,000 measured samples after warm-up. A shutdown race that could discard the final item during a second queue pop was corrected; the executable now checks the sample count.

This functional run took place while repository preparation/publication was active. Its reported median was **38,897.6 µs**, p99 **122,487 µs**, p99.9 **123,036 µs**, and maximum **123,197 µs** at a requested producer rate of 2 million orders/second. These measurements do **not** reproduce the earlier 0.4 µs median. The saved historical timings in `notes.md` remain historical results, and this run is not a controlled explanation of the difference. CPU isolation and system load were not controlled; no hardware-independent latency claim follows from either run.

A meaningful new performance study should record hardware, OS, compiler flags, target rate, sample counts and background load, and repeat comparable workloads under controlled conditions. CI checks correctness and build portability; it does not establish a performance guarantee.
