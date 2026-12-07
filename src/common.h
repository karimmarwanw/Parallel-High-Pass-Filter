/*
 * common.h - shared contract for all three versions (seq / omp / mpi).
 * Agreed in the team plan (00-overview.md). Do not change signatures
 * without telling the whole team.
 */
#ifndef COMMON_H
#define COMMON_H

/* Row-major image, channels interleaved: pixel (x, y, ch) is
 * data[(y * w + x) * c + ch]. c = 1 (grayscale) or 3 (RGB). */
typedef struct {
    int w, h, c;
    unsigned char *data;
} Image;

/* Load an image from disk. On failure returns an Image with data == NULL. */
Image load_image(const char *path);

/* Save an image (PNG). Returns 0 on success, non-zero on failure. */
int save_image(const char *path, const Image *img);

/* Build a k x k kernel (k odd). kernel_file == NULL gives the default kernel:
 * k = 3 -> brief's cross (0 -1 0 / -1 4 -1 / 0 -1 0);
 * k > 3 -> all -1, centre k*k - 1. Caller frees. Returns NULL on error. */
float *make_kernel(int k, const char *kernel_file);

/* Filter one output value at (x, y, ch) with border replication,
 * add `offset` (128 or 0) and clamp to 0..255. */
unsigned char filter_pixel(const unsigned char *src, int w, int h, int c,
                           int x, int y, int ch, const float *K, int k, int offset);

/* Wall-clock time in milliseconds. */
double now_ms(void);

#endif /* COMMON_H */
