#pragma once
#include <stdint.h>

// RGBA_8888 on little-endian ARM64: byte order R,G,B,A.
static void hello_pixels(uint32_t* pixels, int width, int height, int stride)
{
    if (width <= 0 || height <= 0) return;
    const uint32_t background = 0xff241a14;
    const uint32_t foreground = 0xffb6ef74;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            pixels[y * stride + x] = background;

    // One 5x7 glyph per character, including the space.
    const uint8_t text[][7] = {
        {17,17,17,31,17,17,17}, // H
        {31,16,16,30,16,16,31}, // E
        {16,16,16,16,16,16,31}, // L
        {16,16,16,16,16,16,31}, // L
        {14,17,17,17,17,17,14}, // O
        {0,0,0,0,0,0,0},
        {17,17,17,21,21,21,10}, // W
        {14,17,17,17,17,17,14}, // O
        {30,17,17,30,20,18,17}, // R
        {16,16,16,16,16,16,31}, // L
        {30,17,17,17,17,17,30}, // D
        {4,4,4,4,4,0,4}        // !
    };
    int scale = width / 84;
    if (scale > height / 14) scale = height / 14;
    if (scale < 1) scale = 1;
    const int left = (width - 71 * scale) / 2;
    const int top = (height - 7 * scale) / 2;
    for (int i = 0; i < 12; ++i)
        for (int row = 0; row < 7; ++row)
            for (int col = 0; col < 5; ++col)
                if (text[i][row] & (1u << (4 - col)))
                    for (int dy = 0; dy < scale; ++dy)
                        for (int dx = 0; dx < scale; ++dx) {
                            const int x = left + (i * 6 + col) * scale + dx;
                            const int y = top + row * scale + dy;
                            if (x >= 0 && x < width && y >= 0 && y < height)
                                pixels[y * stride + x] = foreground;
                        }
}
