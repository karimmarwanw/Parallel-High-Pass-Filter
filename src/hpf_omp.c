/*
 * hpf_omp.c - OpenMP version. Owner: Zeina.
 * STUB: CLI and output contract only. Write the real code from the course labs.
 *
 * Usage: ./hpf_omp in.png out.png [-k K] [-t THREADS] [--kernel file] [--no-offset]
 *
 * Must print exactly one timing line (filter time only, no file I/O):
 *   TIME mode=omp workers=<N> k=<k> w=<w> h=<h> c=<c> ms=<ms>
 */
#include <stdio.h>
#include <omp.h>
#include "common.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: ./hpf_omp in.png out.png [-k K] [-t THREADS] [--kernel file] [--no-offset]\n");
        return 1;
    }
    (void)argv;
    /* TODO: parse args, load image, build kernel, filter (timed), save,
     * print the TIME line. */
    return 0;
}
