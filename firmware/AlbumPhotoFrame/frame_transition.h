#pragma once
#include <stdint.h>
#include <stddef.h>

static const size_t FRAME_PIXEL_COUNT = 800u * 480u;
// Legacy blend utility; the display now presents one complete image per change.
static const int FRAME_FADE_STEPS = 1;

// Interpolate each RGB565 channel separately: no carries between colors.
static inline void frame_blend_rgb565(const uint16_t *old_pixels,
                                     const uint16_t *new_pixels,
                                     uint16_t *output, size_t count,
                                     unsigned alpha)
{
    if (alpha > 256) alpha = 256;
    const unsigned inverse = 256 - alpha;
    for (size_t i = 0; i < count; ++i) {
        const unsigned a = old_pixels[i], b = new_pixels[i];
        const unsigned red = ((((a >> 11) & 31) * inverse + ((b >> 11) & 31) * alpha + 128) >> 8);
        const unsigned green = ((((a >> 5) & 63) * inverse + ((b >> 5) & 63) * alpha + 128) >> 8);
        const unsigned blue = (((a & 31) * inverse + (b & 31) * alpha + 128) >> 8);
        output[i] = static_cast<uint16_t>((red << 11) | (green << 5) | blue);
    }
}
