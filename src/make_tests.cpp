// make_tests.cpp - bey3mel sowar el test. Owner: Youssef.
// Run: ./make_tests   (men el folder el ra2eesy bta3 el project)
#include <iostream>
#include <cstdlib>
#include "common.h"

using namespace std;

// sora b arqam random (c = 1 gray, c = 3 alwan)
int randomImage(const char *path, int w, int h, int c)
{
    Image img = {w, h, c, new unsigned char[w * h * c]};
    for (int i = 0; i < w * h * c; i++)
        img.data[i] = rand() % 256;
    int error = save_image(path, &img);
    delete[] img.data;
    return error;
}

// sora kolaha loon wa7ed (100), w el pixel elly fel nos = center
int flatImage(const char *path, int w, int h, int center)
{
    Image img = {w, h, 1, new unsigned char[w * h]};
    for (int i = 0; i < w * h; i++)
        img.data[i] = 100;
    img.data[(h / 2) * w + w / 2] = center;
    int error = save_image(path, &img);
    delete[] img.data;
    return error;
}

// sora kebeera: nekarrar test.png ganb ba3daha l7ad ma nemla el 7agm (lel benchmark)
int bigImage(const char *path, int w, int h)
{
    Image src = load_image("data/test.png");
    if (src.data == nullptr)
        return 1;

    Image img = {w, h, 3, new unsigned char[w * h * 3]};
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            for (int ch = 0; ch < 3; ch++)
                img.data[(y * w + x) * 3 + ch] =
                    src.data[((y % src.h) * src.w + (x % src.w)) * 3 + ch];
    int error = save_image(path, &img);
    delete[] src.data;
    delete[] img.data;
    return error;
}

int main()
{
    srand(10); // seed sabet 3ashan nafs el sowar kol marra
    int errors = 0;

    errors += randomImage("data/tests/1x1.png", 1, 1, 3);
    errors += randomImage("data/tests/2x2.png", 2, 2, 3);
    errors += randomImage("data/tests/3x3.png", 3, 3, 3);
    errors += randomImage("data/tests/5x1.png", 5, 1, 3); // as3'ar men el kernel
    errors += randomImage("data/tests/333x777_rgb.png", 333, 777, 3);
    errors += randomImage("data/tests/333x777_gray.png", 333, 777, 1);
    errors += flatImage("data/tests/flat.png", 64, 64, 100);  // el output lazem yetla3 kolo 128
    errors += flatImage("data/tests/hand_5x5.png", 5, 5, 110); // di elly 7asabnaha b edena

    errors += bigImage("data/large/4000x3000.png", 4000, 3000);
    errors += bigImage("data/large/8000x6000.png", 8000, 6000);

    cout << "Test images done, errors: " << errors << endl;
    return errors == 0 ? 0 : 1;
}
