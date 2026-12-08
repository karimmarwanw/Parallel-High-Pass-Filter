// common.h - shared contract for all three versions (seq / omp / mpi).
// Agreed in the team plan (00-overview.md). Do not change signatures
// without telling the whole team.
#ifndef COMMON_H
#define COMMON_H

// Row-major image, channels interleaved: pixel (x, y, ch) is
// data[(y * w + x) * c + ch]. c = 1 (grayscale) or 3 (RGB).
struct Image {
    int w, h, c;
    unsigned char *data;
};

// Load an image from disk. On failure returns an Image with data == nullptr.
// Always loads as RGB (c = 3): a gray or RGBA picture is converted to 3 channels.
// Free the pixels with delete[] img.data.
Image load_image(const char *path);

// Save an image (PNG). Returns 0 on success, non-zero on failure.
int save_image(const char *path, const Image *img);

// Build a k x k kernel (k odd). kernel_file == nullptr gives the default kernel:
//   k = 3 -> brief's cross (0 -1 0 / -1 4 -1 / 0 -1 0)
//   k > 3 -> all -1, centre k*k - 1
// Caller frees with delete[]. Returns nullptr on error.
float *make_kernel(int k, const char *kernel_file);

// Filter one output value at (x, y, ch) with border replication,
// add `offset` (128 or 0) and clamp to 0..255.
unsigned char filter_pixel(const unsigned char *src, int w, int h, int c,
                           int x, int y, int ch, const float *K, int k, int offset);

// Wall-clock time in milliseconds.
double now_ms();

// Command line options shared by the three programs:
//   prog in.png out.png [-k K] [-t THREADS] [--kernel file] [--no-offset]
struct Options {
    const char *in;          // input image
    const char *out;         // output image
    int k;                   // kernel size (odd), default 3
    int threads;             // -t, only used by hpf_omp (0 = OpenMP default)
    const char *kernel_file; // --kernel file, nullptr = default kernel
    int offset;              // 128, or 0 with --no-offset
};

// Fill opt from argv. With --kernel, k is read from the file's first line.
// Returns 0 if ok, 1 on a bad command line (message already printed).
int parse_args(int argc, char **argv, Options *opt);

// Print the one timing line the benchmark scripts read:
//   TIME mode=<mode> workers=<n> k=<k> w=<w> h=<h> c=<c> ms=<ms>
void print_time(const char *mode, int workers, int k, const Image *img, double ms);

#endif // COMMON_H
