# Parallel High Pass Filter

HPC Fall 2026, Project #2 (C++). A 2D high pass (Laplacian) filter in three versions:
**sequential**, **OpenMP** and **MPI**, plus the bonus of any odd kernel size.

## Layout

```
src/
  common.h / common.cpp shared contract: Image, load/save, kernels, filter_pixel, timing
  hpf_seq.cpp           sequential version (reference)
  hpf_omp.cpp           OpenMP version
  hpf_mpi.cpp           MPI version (row blocks + halo rows)
scripts/
  check_all.sh          runs every version and compares outputs to hpf_seq
data/                   input images (data/tests/ = correctness test set)
results/                timing CSV and charts
report/                 report sources and final PDF
Makefile
```

## Build

Needs g++ with OpenMP and an MPI implementation (Open MPI or MPICH, using `mpicxx`).
On macOS install GCC with Homebrew and build with `make CXX=g++-14`, since Apple's g++ has no OpenMP.

```
make          # builds hpf_seq, hpf_omp, hpf_mpi
make seq      # or omp / mpi
make clean
```

## Run

```
./hpf_seq  in.png out.png [-k 3] [--kernel file] [--no-offset]
./hpf_omp  in.png out.png [-k 3] [-t THREADS] [--kernel file] [--no-offset]
mpirun -np P ./hpf_mpi in.png out.png [-k 3] [--kernel file] [--no-offset]
```

- `-k K`: odd kernel size (default 3). k = 3 is the brief's kernel `0 -1 0 / -1 4 -1 / 0 -1 0`;
  larger k uses all -1 with centre k*k - 1.
- `--kernel file`: custom kernel (first line k, then k rows of numbers).
- `--no-offset`: skip the +128 offset (raw output).

Every program prints one timing line (filter time only, no file I/O):

```
TIME mode=omp workers=8 k=5 w=4000 h=3000 c=3 ms=123.45
```

## Workflow

Work on a branch, open a pull request, and merge to `main` after one other member reviews it.
