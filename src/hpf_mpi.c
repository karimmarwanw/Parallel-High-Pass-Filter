/*
 * hpf_mpi.c - MPI version. Owner: Karim.
 * STUB: CLI and output contract only. Write the real code from the course labs.
 *
 * Usage: mpirun -np P ./hpf_mpi in.png out.png [-k K] [--kernel file] [--no-offset]
 *
 * Must print exactly one timing line (filter time only, no file I/O):
 *   TIME mode=mpi workers=<N> k=<k> w=<w> h=<h> c=<c> ms=<ms>
 */
#include <stdio.h>
#include <mpi.h>
#include "common.h"

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    if (argc < 3) {
        fprintf(stderr, "usage: mpirun -np P ./hpf_mpi in.png out.png [-k K] [--kernel file] [--no-offset]\n");
        MPI_Finalize();
        return 1;
    }
    (void)argv;
    /* TODO: parse args, load image, build kernel, filter (timed), save,
     * print the TIME line. */
    MPI_Finalize();
    return 0;
}
