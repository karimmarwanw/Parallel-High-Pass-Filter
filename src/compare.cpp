// compare.cpp - bey2aren sortein pixel b pixel. Owner: Youssef.
// Run: ./compare a.png b.png
// Returns 0 law el sortein zay ba3d bel zabt, 1 law la2.
#include <iostream>
#include "common.h"

using namespace std;

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        cout << "usage: ./compare a.png b.png" << endl;
        return 1;
    }

    Image a = load_image(argv[1]);
    Image b = load_image(argv[2]);
    if (a.data == nullptr || b.data == nullptr)
        return 1;

    if (a.w != b.w || a.h != b.h)
    {
        cout << "Different sizes" << endl;
        return 1;
    }

    int count = 0;   // 3adad el pixels el mokhtalefa
    int maxDiff = 0; // akbar far2

    for (int i = 0; i < a.w * a.h; i++)
    {
        bool different = false;
        for (int ch = 0; ch < 3; ch++)
        {
            int diff = a.data[i * 3 + ch] - b.data[i * 3 + ch];
            if (diff < 0) diff = -diff;
            if (diff > 0) different = true;
            if (diff > maxDiff) maxDiff = diff;
        }
        if (different) count++;
    }

    cout << "Different pixels: " << count << ", max difference: " << maxDiff << endl;

    delete[] a.data;
    delete[] b.data;
    return count == 0 ? 0 : 1;
}
