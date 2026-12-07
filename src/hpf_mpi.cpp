// hpf_mpi.cpp - MPI version. Owner: Karim.
// STUB: CLI and output contract only. Write the real code from the course labs.
//
// Usage: mpirun -np P ./hpf_mpi in.png out.png [-k K] [--kernel file] [--no-offset]
//
// Must print exactly one timing line from rank 0 (filter time only, no file I/O):
//   TIME mode=mpi workers=<P> k=<k> w=<w> h=<h> c=<c> ms=<ms>
#include <iostream>
#include "mpi.h"
#include "common.h"

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank = 0, size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    (void)size;

    if (argc < 3) {
        if (rank == 0)
            std::cerr << "usage: mpirun -np P ./hpf_mpi in.png out.png [-k K] [--kernel file] [--no-offset]" << std::endl;
        MPI_Finalize();
        return 1;
    }
    (void)argv;
    // TODO: rank 0 loads image + kernel, broadcast sizes, scatter row blocks
    // (+ halo rows), filter own rows, gather to rank 0, save, print TIME line.

    MPI_Finalize();
    return 0;
}
