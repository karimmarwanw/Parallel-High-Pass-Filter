# Results

## Test machine and method

All timings were taken on one machine, a MacBook Air with an Apple M1 chip: 8 cores, of which
4 are fast performance cores and 4 are slower efficiency cores (no hyper-threading), 8 GB of RAM,
macOS 26.1. The sequential and OpenMP versions were built with GCC 16 (`make CXX=g++-16`, `-O2`),
the MPI version with Open MPI 5.0.11's `mpicxx` wrapper. The laptop was plugged in and other
programs were closed.

- **What is timed:** only the filtering, as printed by each program's `TIME` line. Reading and
  writing the PNG files is not included. For MPI the time is measured on rank 0 and includes
  sending each process its rows (plus halo rows) and collecting the results, because that
  communication is part of the cost of the MPI version.
- **Repetitions:** every configuration was run 3 times and we report the **median**, which is
  less affected by a single slow run than the mean.
- **Grid:** 4 image sizes (512x512, 2000x1956, 4000x3000, 8000x6000, all RGB), kernel sizes
  k = 3, 5, 7, 9, the sequential version, OpenMP with 1, 2, 4, 8 threads and MPI with 1, 2, 4, 8
  processes. That is 144 configurations and 432 timed runs, all successful.
- **Correctness first:** before timing, `scripts/check_all.sh` compared the OpenMP and MPI
  outputs with the sequential output for every test image and k = 3, 5, 7, 9: 288 checks passed, 0 failed.
- **Reproduce:** `bash scripts/bench.sh && python3 scripts/plots.py`.

**Speedup** S = T_seq / T_p and **efficiency** E = S / p, where p is the number of threads or
processes and T_seq is the sequential time for the same image and kernel.

## Main comparison (k = 3)

Median filter time in ms, with the speedup over the sequential version in brackets.

| Version | Workers | 512x512 | 2000x1956 | 4000x3000 | 8000x6000 |
|---|---|---|---|---|---|
| Sequential | 1 | 7.3 (1.00x) | 108.6 (1.00x) | 335.4 (1.00x) | 1353.1 (1.00x) |
| OpenMP | 1 | 7.3 (1.00x) | 108.8 (1.00x) | 335.5 (1.00x) | 1365.8 (0.99x) |
| OpenMP | 2 | 3.7 (1.95x) | 55.6 (1.95x) | 170.3 (1.97x) | 685.1 (1.97x) |
| OpenMP | 4 | 2.4 (3.02x) | 29.0 (3.74x) | 88.7 (3.78x) | 356.3 (3.80x) |
| OpenMP | 8 | **1.7 (4.27x)** | **22.9 (4.74x)** | **69.1 (4.85x)** | 385.1 (3.51x) |
| MPI | 1 | 7.3 (1.00x) | 107.8 (1.01x) | 337.9 (0.99x) | 1417.9 (0.95x) |
| MPI | 2 | 3.9 (1.86x) | 57.4 (1.89x) | 176.6 (1.90x) | 715.6 (1.89x) |
| MPI | 4 | 2.2 (3.32x) | 30.5 (3.56x) | 93.6 (3.58x) | 378.8 (3.57x) |
| MPI | 8 | 4.1 (1.77x) | 30.6 (3.54x) | 84.4 (3.97x) | **346.0 (3.91x)** |

Best speedup for each kernel size at 8 workers (4000x3000 image):

| k | Sequential (ms) | OpenMP 8 threads | MPI 8 processes |
|---|---|---|---|
| 3 | 335.4 | 69.1 ms (4.85x) | 84.4 ms (3.97x) |
| 5 | 760.6 | 153.4 ms (4.96x) | 175.6 ms (4.33x) |
| 7 | 1617.6 | 313.8 ms (5.15x) | 338.1 ms (4.78x) |
| 9 | 2689.3 | 507.8 ms (5.30x) | 554.5 ms (4.85x) |

The full tables for all kernel sizes are in `results/table.md`, and every run is in `results/raw.csv`.

Figures (from `results/`):
- `time_vs_workers.png`: filter time vs workers, 4000x3000, k = 3
- `speedup.png`: speedup vs workers with the ideal line S = p
- `efficiency.png`: efficiency vs workers with the ideal line E = 1
- `time_vs_k.png`: time vs kernel size (bonus), 4000x3000, 8 workers
- `speedup_by_size.png` and `speedup_by_size_k9.png`: speedup at 8 workers for each image size

## Which version is fastest

**OpenMP is the fastest version in 15 of the 16 image and kernel combinations**, with 8 threads
in 14 of them (for 512x512 with k = 5, 4 threads were slightly faster than 8: 4.5 ms against 4.9 ms,
because such a small job gains little from the slow cores). The only exception is the 8000x6000 image with k = 3, where MPI with 8 processes had the lower
median (346 ms against 385 ms). That case is close and noisy: the three OpenMP runs were 276, 395
and 385 ms, so the best OpenMP run was faster than any MPI run. At this size the program works on
about 290 MB of image data on a laptop with 8 GB of RAM, and the k = 3 filter does very little
work per byte, so memory bandwidth, rather than the cores, sets the speed.

With 1 worker both parallel versions cost almost nothing extra: OpenMP with 1 thread is within
1% of the sequential time. MPI with 1 process is up to 5% slower, mostly on the largest image;
it is built by a different compiler (the `mpicxx` wrapper) and keeps a separate output buffer.

Up to 4 workers the two versions are close: on the three larger images OpenMP is 2 to 6% ahead,
and on the 512x512 image the difference is a fraction of a millisecond either way. The real gap
opens at 8 workers.

## Where the speedup flattens

From 1 to 4 workers the speedup is almost ideal: 1.97x at 2 threads and 3.78x at 4 threads for
the 4000x3000 image (efficiency 0.95). Going from 4 to 8 workers gives much less: 4.85x for OpenMP
(efficiency 0.61) and 3.97x for MPI (efficiency 0.50). The main reason is the hardware: the M1 has
only **4 performance cores**. Workers 5 to 8 run on the efficiency cores, which are much slower, so
doubling the workers does not double the computing power. 8 workers on this chip are worth
roughly 5 to 6 performance cores, which matches the best speedups we measured (5.3x at k = 9).

The way each version shares the work explains why OpenMP handles the slow cores better:

- **OpenMP** uses `schedule(guided)`: rows are handed out in shrinking chunks while the loop runs,
  so threads on the fast cores simply take more rows and nobody waits long at the end.
- **MPI** gives every process an equal block of rows before the work starts. A process that lands
  on an efficiency core needs longer for the same number of rows, and rank 0 must wait for the
  slowest one. On top of that, rank 0 sends the blocks and receives the results one process at
  a time, which takes longer as the number of processes grows.

The small 512x512 image shows the cost of communication most clearly. The whole sequential filter
takes only 7.3 ms, so for MPI with 8 processes sending the blocks and collecting the results is a
large part of the time: it gets slower than with 4 processes (4.1 ms against 2.2 ms) and its
speedup falls to 1.77x. OpenMP threads share memory and need no copying, so OpenMP still reaches
4.27x on the small image.

We can also estimate the serial (non-parallel) fraction from the measured speedup with the
Karp-Flatt metric, e = (1/S - 1/p) / (1 - 1/p). For OpenMP at 4 threads e is about 0.02, so only
about 2% of the work behaves as serial, and by **Amdahl's law** (the speedup can never exceed
1 / serial fraction) the algorithm itself is not the limit here. At 8 workers e rises to 0.09 for
OpenMP and 0.15 for MPI, which shows that the extra loss comes from the slower cores, load
imbalance and communication, not from serial code.

## Effect of the kernel size (bonus)

Each output value needs k x k multiply-adds, so the work grows with k^2. The measured times follow
this closely: for the 4000x3000 image the sequential time goes from 335 ms (k = 3, 9 taps) to
2689 ms (k = 9, 81 taps), 8.0 times longer for 9 times more taps. Per tap that is about 37 ms at
k = 3 and about 33 ms for k = 5, 7 and 9; at k = 3 the fixed costs per pixel (loops, clamping
at the borders, writing the result) still count a little.

A larger kernel also **parallelises better**. At 8 workers the speedup rises with k for both
versions: OpenMP from 4.85x (k = 3) to 5.30x (k = 9) and MPI from 3.97x to 4.85x. With a bigger
kernel each pixel does more arithmetic for the same amount of memory traffic and the same number
of rows sent between MPI processes, so memory bandwidth and communication take a smaller share of
the total time. MPI benefits most, because its communication cost does not depend on k at all
(only the halo grows, by k / 2 rows on each side).

## Summary

- Both parallel versions give correct, identical output and scale almost perfectly up to the
  4 performance cores of the test machine (about 3.6x to 3.8x on 4 workers).
- OpenMP is the faster version on this single shared-memory machine: no data has to be copied,
  and its guided schedule balances the work between fast and slow cores. Its best result is a
  5.35x speedup (2000x1956, k = 9, 8 threads).
- MPI pays for sending and collecting the image blocks and for its fixed, equal split. This hurts on
  small images and at 8 processes, but it matters less as images and kernels grow. On a cluster
  with several machines, MPI would be the only one of the two that can use more than one machine.
- Bigger kernels cost about k^2 more time but scale better, so the bonus kernels are where the
  parallel versions pay off most.
