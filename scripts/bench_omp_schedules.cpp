#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <memory>
#include <vector>

#include <omp.h>
#include "common.h"

// The runner builds each schedule with and without collapse(2) from src/hpf_omp.cpp.
int filter_static(const Image &, Image &, const float *, int, int);
int filter_dynamic16(const Image &, Image &, const float *, int, int);
int filter_guided(const Image &, Image &, const float *, int, int);
int filter_collapsed_static(const Image &, Image &, const float *, int, int);
int filter_collapsed_dynamic16(const Image &, Image &, const float *, int, int);
int filter_collapsed_guided(const Image &, Image &, const float *, int, int);

struct Variant {
    const char *layout;
    const char *name;
    int (*filter)(const Image &, Image &, const float *, int, int);
};

constexpr std::array variants{
    Variant{"rows", "static", filter_static},
    Variant{"collapse(2)", "static", filter_collapsed_static},
    Variant{"rows", "dynamic,16", filter_dynamic16},
    Variant{"collapse(2)", "dynamic,16", filter_collapsed_dynamic16},
    Variant{"rows", "guided", filter_guided},
    Variant{"collapse(2)", "guided", filter_collapsed_guided},
};
constexpr std::array kernel_sizes{3, 7};
constexpr std::array thread_counts{1, 2, 4, 8};
constexpr std::size_t trial_count = 3;

static void resize_nearest(const Image &original, Image &resized)
{
    for (int y = 0; y < resized.h; ++y) {
        const int original_y = y * original.h / resized.h;
        for (int x = 0; x < resized.w; ++x) {
            const int original_x = x * original.w / resized.w;
            const auto from = (static_cast<std::size_t>(original_y) * original.w + original_x) * original.c;
            const auto to = (static_cast<std::size_t>(y) * resized.w + x) * resized.c;
            std::copy_n(original.data + from, original.c, resized.data + to);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        std::cerr << "Usage: bench_omp_schedules <input-image>\n";
        return 1;
    }
    const Image original = load_image(argv[1]);
    const std::unique_ptr<unsigned char[]> original_pixels(original.data);
    if (!original_pixels) {
        return 1;
    }

    constexpr int width = 4000;
    constexpr int height = 3000;
    constexpr int offset = 128;
    const auto bytes = static_cast<std::size_t>(width) * height * original.c;
    std::vector<unsigned char> pixels(bytes), result(bytes), reference(bytes);
    Image input{width, height, original.c, pixels.data()};
    Image output{width, height, original.c, result.data()};
    Image expected{width, height, original.c, reference.data()};

    resize_nearest(original, input);
    std::cout << "INPUT " << width << 'x' << height << " c=" << original.c << std::endl;
    std::cout << std::fixed << std::setprecision(2);

    for (int k : kernel_sizes) {
        const std::unique_ptr<float[]> kernel(make_kernel(k, nullptr));
        if (!kernel) {
            return 1;
        }

        omp_set_num_threads(1);
        if (filter_static(input, expected, kernel.get(), k, offset) != 1) {
            std::cerr << "The reference run did not use one thread.\n";
            return 1;
        }

        for (int threads : thread_counts) {
            omp_set_num_threads(threads);
            for (const auto &variant : variants) {
                const int workers = variant.filter(input, output, kernel.get(), k, offset);
                if (workers != threads || result != reference) {
                    std::cerr << "Warm-up failed for k=" << k << " threads=" << threads
                              << " layout=" << variant.layout << " schedule=" << variant.name
                              << " workers=" << workers << '\n';
                    return 1;
                }
            }

            std::array<std::array<double, trial_count>, variants.size()> times{};
            for (std::size_t trial = 0; trial < trial_count; ++trial) {
                for (std::size_t slot = 0; slot < variants.size(); ++slot) {
                    // Rotate schedule pairs and alternate which layout goes first.
                    const auto pair = (slot / 2 + trial) % (variants.size() / 2);
                    const auto index = 2 * pair + (slot + trial) % 2;
                    const auto &variant = variants[index];
                    // An unwritten byte must differ from the reference, even after a good run.
                    std::transform(reference.begin(), reference.end(), result.begin(),
                                   [](unsigned char value) { return 255 - value; });
                    const double start = omp_get_wtime();
                    const int workers = variant.filter(input, output, kernel.get(), k, offset);
                    const double elapsed_ms = (omp_get_wtime() - start) * 1000.0;

                    if (workers != threads || !std::isfinite(elapsed_ms) || elapsed_ms <= 0.0 ||
                        result != reference) {
                        std::cerr << "Timed run failed for k=" << k << " threads=" << threads
                                  << " layout=" << variant.layout << " schedule=" << variant.name
                                  << " workers=" << workers << '\n';
                        return 1;
                    }
                    times[index][trial] = elapsed_ms;
                }
            }

            for (std::size_t index = 0; index < variants.size(); ++index) {
                auto sorted = times[index];
                std::sort(sorted.begin(), sorted.end());
                std::cout << "RESULT k=" << k << " threads=" << threads
                          << " layout=" << variants[index].layout
                          << " schedule=" << variants[index].name
                          << " median_ms=" << sorted[trial_count / 2]
                          << " trials_ms=" << times[index][0] << ',' << times[index][1]
                          << ',' << times[index][2] << std::endl;
            }
        }
    }

    constexpr auto run_count = kernel_sizes.size() * thread_counts.size() * variants.size() * trial_count;
    std::cout << "PASS " << run_count << " timed runs matched the one-thread static reference.\n";
    return 0;
}
