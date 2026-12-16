#include <iostream>
#include "mpi.h"
#include "common.h"

using namespace std;

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int size;
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    int rank;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    Options opt;
    Image in = {0, 0, 0, nullptr};
    float *K = nullptr;
    int info[6] = {0, 0, 0, 0, 0, 0};

    if (rank == 0)
    {
        if (parse_args(argc, argv, &opt) == 0)
        {
            in = load_image(opt.in);
            if (in.data != nullptr)
                K = make_kernel(opt.k, opt.kernel_file);
            if (in.data != nullptr && K != nullptr)
            {
                info[0] = 1;
                info[1] = in.w;
                info[2] = in.h;
                info[3] = in.c;
                info[4] = opt.k;
                info[5] = opt.offset;
            }
        }
    }

    MPI_Bcast(info, 6, MPI_INT, 0, MPI_COMM_WORLD);

    if (info[0] == 0)
    {
        delete[] in.data;
        delete[] K;
        MPI_Finalize();
        return 1;
    }

    int w = info[1];
    int h = info[2];
    int c = info[3];
    int k = info[4];
    int offset = info[5];
    int r = k / 2;
    int rowSize = w * c;

    if (rank != 0)
        K = new float[k * k];
    MPI_Bcast(K, k * k, MPI_FLOAT, 0, MPI_COMM_WORLD);

    int rows = h / size;
    int extra = h % size;

    int count = rows;
    int start = rank * rows + extra;
    if (rank < extra)
    {
        count = rows + 1;
        start = rank * (rows + 1);
    }

    int lo = start - r;
    int hi = start + count - 1 + r;
    if (lo < 0) lo = 0;
    if (hi > h - 1) hi = h - 1;
    int localH = hi - lo + 1;

    Image out = {w, h, c, nullptr};
    unsigned char *localIn = nullptr;
    unsigned char *localOut = nullptr;
    double startTime = 0;

    if (rank == 0)
    {
        out.data = new unsigned char[h * rowSize];

        startTime = now_ms();

        for (int p = 1; p < size; p++)
        {
            int pCount = rows;
            int pStart = p * rows + extra;
            if (p < extra)
            {
                pCount = rows + 1;
                pStart = p * (rows + 1);
            }
            if (pCount == 0)
                continue;

            int pLo = pStart - r;
            int pHi = pStart + pCount - 1 + r;
            if (pLo < 0) pLo = 0;
            if (pHi > h - 1) pHi = h - 1;

            MPI_Send(in.data + pLo * rowSize, (pHi - pLo + 1) * rowSize, MPI_UNSIGNED_CHAR, p, 0, MPI_COMM_WORLD);
        }

        localIn = in.data + lo * rowSize;
        localOut = out.data + start * rowSize;
    }
    else if (count > 0)
    {
        localIn = new unsigned char[localH * rowSize];
        localOut = new unsigned char[count * rowSize];

        MPI_Status stat;
        MPI_Recv(localIn, localH * rowSize, MPI_UNSIGNED_CHAR, 0, 0, MPI_COMM_WORLD, &stat);
    }

    for (int y = start; y < start + count; y++)
    {
        for (int x = 0; x < w; x++)
        {
            for (int ch = 0; ch < c; ch++)
            {
                localOut[((y - start) * w + x) * c + ch] =
                    filter_pixel(localIn, w, localH, c, x, y - lo, ch, K, k, offset);
            }
        }
    }

    if (rank == 0)
    {
        for (int p = 1; p < size; p++)
        {
            int pCount = rows;
            int pStart = p * rows + extra;
            if (p < extra)
            {
                pCount = rows + 1;
                pStart = p * (rows + 1);
            }
            if (pCount == 0)
                continue;

            MPI_Status stat;
            MPI_Recv(out.data + pStart * rowSize, pCount * rowSize, MPI_UNSIGNED_CHAR, p, 1, MPI_COMM_WORLD, &stat);
        }

        double endTime = now_ms();

        int error = save_image(opt.out, &out);
        if (error == 0)
            print_time("mpi", size, k, &in, endTime - startTime);

        delete[] in.data;
        delete[] out.data;
        delete[] K;
        MPI_Finalize();
        return error;
    }

    if (count > 0)
    {
        MPI_Send(localOut, count * rowSize, MPI_UNSIGNED_CHAR, 0, 1, MPI_COMM_WORLD);
        delete[] localIn;
        delete[] localOut;
    }
    delete[] K;
    MPI_Finalize();
    return 0;
}
