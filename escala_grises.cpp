#include "escala_grises.h"
void rgb_to_grayscale(unsigned char *rgb_image, unsigned char *gray_image, int width, int height)
{
    for (int i = 0; i < width * height; ++i)
    {
        int r = rgb_image[3 * i];
        int g = rgb_image[3 * i + 1];
        int b = rgb_image[3 * i + 2];
        // Convert to grayscale using luminosity method
        gray_image[i] = static_cast<unsigned char>(0.21 * r + 0.72 * g + 0.07 * b);
    }
}