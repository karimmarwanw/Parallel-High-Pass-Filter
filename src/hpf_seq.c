/*
 * hpf_seq.c - Sequential version. Owner: Youssef.
 * STUB: CLI and output contract only. Write the real code from the course labs.
 *
 * Usage: ./hpf_seq in.png out.png [-k K] [--kernel file] [--no-offset]
 *
 * Must print exactly one timing line (filter time only, no file I/O):
 *   TIME mode=seq workers=<N> k=<k> w=<w> h=<h> c=<c> ms=<ms>
 */
#include <stdio.h>
#include "common.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: ./hpf_seq in.png out.png [-k K] [--kernel file] [--no-offset]\n");
        return 1;
    }
    (void)argv;
    /* TODO: parse args, load image, build kernel, filter (timed), save,
     * print the TIME line. */
    return 0;
}
