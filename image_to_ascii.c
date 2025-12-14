#include <stdio.h>
#include <string.h>
/*
Library used for image loading/decoding from file/memory: JPG, PNG, TGA, BMP, PSD, GIF, HDR, PIC
Please go check documentation in https://github.com/nothings/stb/blob/master/stb_image.h
*/
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Characters that represent pixel brightness
static const char *DEFAULT_CHARS = "`^\",:;Il!i~+_-?][}(1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao#MW&8%B@S";

void print_usage(const char *prog) {
    printf("Usage: %s [-w width] [-g gamma] [-i] [-c charset] <image_file>\n", prog);
    printf("  -w width     : target output width in characters (default 100)\n");
    printf("  -g gamma     : gamma correction (default 1.0; >1 darker, <1 lighter)\n");
    printf("  -i           : invert brightness -> char mapping\n");
    printf("  -c charset   : override character ramp (dark -> bright)\n");
    printf("\nExample: %s -w 120 -g 1.2 -i picture.png\n", prog);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    int target_width = 100;
    double gamma = 1.0;
    int invert = 0;
    const char *chars = DEFAULT_CHARS;
    const char *filename = NULL;

    // Simple option parsing
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-') {
            if (!strcmp(argv[i], "-w") && i + 1 < argc) {
                target_width = atoi(argv[++i]);
                if (target_width <= 0) target_width = 100;
            } else if (!strcmp(argv[i], "-g") && i + 1 < argc) {
                gamma = atof(argv[++i]);
                if (gamma <= 0) gamma = 1.0;
            } else if (!strcmp(argv[i], "-i")) {
                invert = 1;
            } else if (!strcmp(argv[i], "-c") && i + 1 < argc) {
                chars = argv[++i];
                if (strlen(chars) == 0) chars = DEFAULT_CHARS;
            } else {
                fprintf(stderr, "Unknown option: %s\n", argv[i]);
                print_usage(argv[0]);
                return 1;
            }
        } else {
            filename = argv[i];
        }
    }

    if (!filename) {
        print_usage(argv[0]);
        return 1;
    }

    int w = 0, h = 0, channels = 0;
    unsigned char *data = stbi_load(filename, &w, &h, &channels, 0);
    if (!data) {
        fprintf(stderr, "Failed to load image '%s'\n", filename);
        return 2;
    }

    if (w <= 0 || h <= 0) {
        fprintf(stderr, "Invalid image dimensions\n");
        stbi_image_free(data);
        return 3;
    }

    // Terminal character aspect ratio correction:
    // many terminals are roughly twice as tall as wide, so use a factor ~0.5.
    // You can tweak this if characters look stretched vertically.
    const double char_aspect = 0.5;

    if (target_width <= 0) target_width = 100;
    if (target_width > w) target_width = w; // don't enlarge beyond original

    double scale = (double)target_width / (double)w;
    int out_w = target_width;
    int out_h = (int)floor(h * scale * char_aspect);
    if (out_h < 1) out_h = 1;

    size_t charsLen = strlen(chars);
    // Build lookup table mapping brightness [0..255] -> character
    char lookup[256];
    for (int b = 0; b < 256; ++b) {
        double normalized = (double)b / 255.0;
        // apply gamma correction
        double corrected = pow(normalized, 1.0 / gamma);
        if (corrected < 0.0) corrected = 0.0;
        if (corrected > 1.0) corrected = 1.0;
        // map to index 0..charsLen-1
        int idx = (int)floor(corrected * (charsLen - 1) + 0.5);
        if (idx < 0) idx = 0;
        if (idx >= (int)charsLen) idx = (int)charsLen - 1;
        if (invert) idx = (int)(charsLen - 1 - idx);
        lookup[b] = chars[idx];
    }

    // We'll do nearest-neighbor sampling from original image
    // For each output cell (ox, oy), find source pixel (sx, sy)
    for (int oy = 0; oy < out_h; ++oy) {
        double src_yf = ((double)oy + 0.5) * (double)h / (double)out_h; // center sampling
        int sy = (int)src_yf;
        if (sy < 0) sy = 0;
        if (sy >= h) sy = h - 1;

        for (int ox = 0; ox < out_w; ++ox) {
            double src_xf = ((double)ox + 0.5) * (double)w / (double)out_w;
            int sx = (int)src_xf;
            if (sx < 0) sx = 0;
            if (sx >= w) sx = w - 1;

            // compute pixel index in data (row-major)
            size_t base = ((size_t)sy * (size_t)w + (size_t)sx) * (size_t)channels;
            unsigned char r = 0, g = 0, b = 0;
            if (channels == 1) {
                r = g = b = data[base];
            } else if (channels == 2) {
                r = g = b = data[base]; // gray + alpha
            } else {
                // channels >= 3 : RGB present
                r = data[base];
                g = data[base + 1];
                b = data[base + 2];
                // ignore alpha and extras
            }

            // Luminance using perceptual weights (slightly better than simple average)
            // Y' = 0.299 R + 0.587 G + 0.114 B
            int lum = (int)(0.299 * r + 0.587 * g + 0.114 * b + 0.5);
            if (lum < 0) lum = 0;
            if (lum > 255) lum = 255;
            putchar(lookup[lum]);
        }
        putchar('\n');
    }

    stbi_image_free(data);
    return 0;
}
