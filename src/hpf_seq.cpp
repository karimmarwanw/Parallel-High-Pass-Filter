// hpf_seq.cpp - Sequential version. Owner: Youssef.
// Run: ./hpf_seq in.png out.png [-k K] [--kernel file] [--no-offset]
#include <iostream>
#include "common.h"

using namespace std;

int main(int argc, char **argv)
{
    Options opt;
    if (parse_args(argc, argv, &opt) != 0)
        return 1;

    Image in = load_image(opt.in);
    if (in.data == nullptr)
        return 1;

    float *K = make_kernel(opt.k, opt.kernel_file);
    if (K == nullptr)
        return 1;

    // el output nafs 7agm el input
    Image out = in;
    out.data = new unsigned char[in.w * in.h * in.c];

    double start = now_ms();

    // kol satr, kol pixel, kol loon (R, G, B): ne7seb el filter
    for (int y = 0; y < in.h; y++)
    {
        for (int x = 0; x < in.w; x++)
        {
            for (int ch = 0; ch < in.c; ch++)
            {
                out.data[(y * in.w + x) * in.c + ch] =
                    filter_pixel(in.data, in.w, in.h, in.c, x, y, ch, K, opt.k, opt.offset);
            }
        }
    }

    double end = now_ms();

    int error = save_image(opt.out, &out);
    if (error == 0)
        print_time("seq", 1, opt.k, &in, end - start);

    delete[] in.data;
    delete[] out.data;
    delete[] K;
    return error;
}
