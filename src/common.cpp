// common.cpp - el code el moshtarak ben el 3 versions (seq / omp / mpi).
// Owner: Adam.
// Fekret el template bta3 el course (inputImage / createImage) bas b stb_image
// badal System.Drawing 3ashan yeshtaghal 3ala Mac w Linux.
#include <iostream>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <chrono>
#include "common.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

using namespace std;

Image load_image(const char *path)
{
    Image img = {0, 0, 0, nullptr};
    int w, h, original_c;

    // nekra el sora w ne7awelha le 3 alwan (R, G, B) 7atta law kanet gray aw RGBA
    unsigned char *pixels = stbi_load(path, &w, &h, &original_c, 3);
    if (pixels == nullptr)
    {
        cerr << "Error: can't read image " << path << endl;
        return img;
    }

    img.w = w;
    img.h = h;
    img.c = 3;
    // nenas5ha fe array b new[] 3ashan kol 7aga fel project tetmese7 b delete[]
    img.data = new unsigned char[w * h * 3];
    memcpy(img.data, pixels, w * h * 3);
    stbi_image_free(pixels);
    return img;
}

int save_image(const char *path, const Image *img)
{
    // stride = 3adad el bytes fe kol satr
    int ok = stbi_write_png(path, img->w, img->h, img->c, img->data, img->w * img->c);
    if (!ok)
    {
        cerr << "Error: can't save image " << path << endl;
        return 1;
    }
    return 0;
}

float *make_kernel(int k, const char *kernel_file)
{
    if (k < 1 || k % 2 == 0)
    {
        cerr << "Error: kernel size must be odd (3, 5, 7, ...)" << endl;
        return nullptr;
    }

    float *K = new float[k * k];

    // --kernel file: awel satr feeh k, ba3deha k*k arqam
    if (kernel_file != nullptr)
    {
        ifstream f(kernel_file);
        int file_k = 0;
        f >> file_k;
        if (file_k != k)
        {
            cerr << "Error: bad kernel file " << kernel_file << endl;
            delete[] K;
            return nullptr;
        }
        for (int i = 0; i < k * k; i++)
        {
            if (!(f >> K[i]))
            {
                cerr << "Error: kernel file " << kernel_file << " needs " << k * k << " numbers" << endl;
                delete[] K;
                return nullptr;
            }
        }
        return K;
    }

    // k = 3: nafs el kernel elly fel brief
    //   0 -1  0
    //  -1  4 -1
    //   0 -1  0
    if (k == 3)
    {
        float brief[9] = {0, -1, 0,
                          -1, 4, -1,
                          0, -1, 0};
        for (int i = 0; i < 9; i++)
            K[i] = brief[i];
        return K;
    }

    // bonus (k > 3): kol el kernel -1 w el nos k*k - 1, fa el magmoo3 = 0 zay el brief
    // (sora sada mafeehash ta3'yeer tetla3 128 = gray)
    for (int i = 0; i < k * k; i++)
        K[i] = -1;
    K[(k / 2) * k + (k / 2)] = k * k - 1;
    return K;
}

unsigned char filter_pixel(const unsigned char *src, int w, int h, int c,
                           int x, int y, int ch, const float *K, int k, int offset)
{
    int r = k / 2; // nos el kernel (3x3 -> 1, 5x5 -> 2)
    float sum = 0;

    for (int i = -r; i <= r; i++)
    {
        for (int j = -r; j <= r; j++)
        {
            // border replication: law el gar barra el sora nakhod a2rab pixel 3al 7arf
            int yy = y + i;
            int xx = x + j;
            if (yy < 0) yy = 0;
            if (yy > h - 1) yy = h - 1;
            if (xx < 0) xx = 0;
            if (xx > w - 1) xx = w - 1;

            sum += K[(i + r) * k + (j + r)] * src[(yy * w + xx) * c + ch];
        }
    }

    // nezawed el offset (128) w ne2arrab, ba3deha clamp 0..255 zay createImage fel template
    int value = (int)(sum + offset + 0.5f);
    if (value < 0) value = 0;
    if (value > 255) value = 255;
    return (unsigned char)value;
}

double now_ms()
{
    // wall-clock (msh clock() bta3 el template: clock() bey7seb wa2t el CPU lkol el threads ma3 ba3d)
    using namespace std::chrono;
    return duration<double, milli>(steady_clock::now().time_since_epoch()).count();
}

int parse_args(int argc, char **argv, Options *opt)
{
    if (argc < 3)
    {
        cerr << "usage: " << argv[0] << " in.png out.png [-k K] [-t THREADS] [--kernel file] [--no-offset]" << endl;
        return 1;
    }

    opt->in = argv[1];
    opt->out = argv[2];
    opt->k = 3;
    opt->threads = 0;
    opt->kernel_file = nullptr;
    opt->offset = 128;

    for (int i = 3; i < argc; i++)
    {
        if (strcmp(argv[i], "-k") == 0 && i + 1 < argc)
            opt->k = atoi(argv[++i]);
        else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc)
            opt->threads = atoi(argv[++i]);
        else if (strcmp(argv[i], "--kernel") == 0 && i + 1 < argc)
            opt->kernel_file = argv[++i];
        else if (strcmp(argv[i], "--no-offset") == 0)
            opt->offset = 0;
        else
        {
            cerr << "Error: unknown option " << argv[i] << endl;
            return 1;
        }
    }

    // law fe kernel file, el k byetkhad men awel satr feeh
    if (opt->kernel_file != nullptr)
    {
        ifstream f(opt->kernel_file);
        if (!(f >> opt->k))
        {
            cerr << "Error: can't read kernel file " << opt->kernel_file << endl;
            return 1;
        }
    }

    if (opt->k < 1 || opt->k % 2 == 0)
    {
        cerr << "Error: kernel size must be odd (3, 5, 7, ...)" << endl;
        return 1;
    }
    if (opt->threads < 0)
    {
        cerr << "Error: threads must be positive" << endl;
        return 1;
    }
    return 0;
}

void print_time(const char *mode, int workers, int k, const Image *img, double ms)
{
    printf("TIME mode=%s workers=%d k=%d w=%d h=%d c=%d ms=%.2f\n",
           mode, workers, k, img->w, img->h, img->c, ms);
}
