/*
 * common.c - STUB so everyone can compile against common.h.
 * Owner: Adam. Replace each TODO with the real implementation
 * (based on the course lab code).
 */
#include <stdlib.h>
#include "common.h"

Image load_image(const char *path)
{
    (void)path;
    Image img = {0, 0, 0, NULL};
    /* TODO: real loader (grayscale + RGB, PNG/JPG). */
    return img;
}

int save_image(const char *path, const Image *img)
{
    (void)path;
    (void)img;
    /* TODO: real PNG writer. */
    return 1;
}

float *make_kernel(int k, const char *kernel_file)
{
    (void)k;
    (void)kernel_file;
    /* TODO: default kernels + --kernel file loader (bonus). */
    return NULL;
}

unsigned char filter_pixel(const unsigned char *src, int w, int h, int c,
                           int x, int y, int ch, const float *K, int k, int offset)
{
    (void)src; (void)w; (void)h; (void)c;
    (void)x; (void)y; (void)ch; (void)K; (void)k; (void)offset;
    /* TODO: convolution with border replication, + offset, clamp 0..255. */
    return 0;
}

double now_ms(void)
{
    /* TODO: wall-clock time in ms. */
    return 0.0;
}
