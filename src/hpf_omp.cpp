// hpf_omp.cpp - OpenMP version. Owner: Zeina.
//
// Usage: ./hpf_omp in.png out.png [-k K] [-t THREADS] [--kernel file] [--no-offset]
//
// Must print exactly one timing line (filter time only, no file I/O):
//   TIME mode=omp workers=<threads> k=<k> w=<w> h=<h> c=<c> ms=<ms>
#include <cstddef>
#include <memory>
#include <omp.h>
#include "common.h"

static int filter_image(const Image &input, Image &output, const float *kernel,
                        int k, int offset)
{
    // Simple loop bounds let MSVC compile both the row and collapse(2) benchmarks.
    const int width = input.w;
    const int height = input.h;
    int workers = 1;
    #pragma omp parallel default(none) shared(input, output, kernel, k, offset, workers, width, height)
    {
        #pragma omp master
        {
            workers = omp_get_num_threads();
        }

        // Each output pixel has one writer. All threads can read the original image.
        #pragma omp for schedule(guided)
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const std::size_t pixel_index =
                    (static_cast<std::size_t>(y) * width + x) * input.c;
                for (int channel = 0; channel < input.c; ++channel) {
                    output.data[pixel_index + channel] = filter_pixel(
                        input.data, width, height, input.c, x, y, channel, kernel, k, offset);
                }
            }
        }
    }
    return workers;
}

int main(int argc, char **argv)
{
    Options options{};
    if (parse_args(argc, argv, &options) != 0) {
        return 1;
    }

    if (options.threads > 0) {
        omp_set_num_threads(options.threads);
    }

    const Image input = load_image(options.in);
    const std::unique_ptr<unsigned char[]> input_pixels(input.data);
    if (!input_pixels) {
        return 1;
    }

    const std::unique_ptr<float[]> kernel(make_kernel(options.k, options.kernel_file));
    if (!kernel) {
        return 1;
    }

    const std::size_t output_bytes = static_cast<std::size_t>(input.w) * input.h * input.c;
    const std::unique_ptr<unsigned char[]> output_pixels(new unsigned char[output_bytes]);
    Image output{input.w, input.h, input.c, output_pixels.get()};

    const double start_seconds = omp_get_wtime();
    const int workers = filter_image(input, output, kernel.get(), options.k, options.offset);
    const double elapsed_ms = (omp_get_wtime() - start_seconds) * 1000.0;

    if (save_image(options.out, &output) != 0) {
        return 1;
    }
    print_time("omp", workers, options.k, &output, elapsed_ms);
    return 0;
}
