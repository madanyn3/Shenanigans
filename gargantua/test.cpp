#include <iostream>
#include <fstream>
#include <cmath>

struct s_Color {
    unsigned char r, g, b;
};

int main () {
    const int width = 800, height = 600;
    std::ofstream img("gargantua.ppm");
    img << "P3\n" << width << ' ' << height << "\n255\n";

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            double u = (double)x / width;
            double v = (double)y / height;

            int r = int(255 * (0.1 + 0.9 * u));
            int g = int(255 * (0.1 + 0.9 * v));
            int b = 50;

            img << r << " " << g << " " << b << "\n"; 
        }
    }
}