// hpf_seq.cpp - Sequential version. Owner: Youssef.
// STUB: CLI and output contract only. Write the real code from the course labs.
//
// Usage: ./hpf_seq in.png out.png [-k K] [--kernel file] [--no-offset]
//
// Must print exactly one timing line (filter time only, no file I/O):
//   TIME mode=seq workers=1 k=<k> w=<w> h=<h> c=<c> ms=<ms>
#include <iostream>
#include "common.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        std::cerr << "usage: ./hpf_seq in.png out.png [-k K] [--kernel file] [--no-offset]" << std::endl;
        return 1;
    }
    (void)argv;
    // TODO: parse args, load image, build kernel, filter (timed), save,
    // print the TIME line.
    return 0;
}
