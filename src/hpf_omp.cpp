// hpf_omp.cpp - OpenMP version. Owner: Zeina.
// STUB: CLI and output contract only. Write the real code from the course labs.
//
// Usage: ./hpf_omp in.png out.png [-k K] [-t THREADS] [--kernel file] [--no-offset]
//
// Must print exactly one timing line (filter time only, no file I/O):
//   TIME mode=omp workers=<threads> k=<k> w=<w> h=<h> c=<c> ms=<ms>
#include <iostream>
#include <omp.h>
#include "common.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        std::cerr << "usage: ./hpf_omp in.png out.png [-k K] [-t THREADS] [--kernel file] [--no-offset]" << std::endl;
        return 1;
    }
    (void)argv;
    // TODO: parse args, omp_set_num_threads, load image, build kernel,
    // filter (timed with omp_get_wtime), save, print the TIME line.
    return 0;
}
