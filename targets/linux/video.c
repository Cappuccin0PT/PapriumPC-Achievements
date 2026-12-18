// SPDX-License-Identifier: GPL-3.0-or-later
#include "video.h"
#include "pc_config.h"
#include <math.h>

static SDL_Texture *texture;
static int previous_filter = -1;

// Three subpixels per source pixel for the CRT masks. SDL scales the result.
static uint32_t effect[PC_PICTURE_H * 3][PC_WIDE_W * 3];
static unsigned channel(unsigned c, unsigned gain) {
    unsigned v = (c & 255) * gain / 256;
    return v > 255 ? 255 : v;
}
static uint32_t tint(uint32_t color, int x, int y, int filter) {
    int gain = y % 3 == 2 ? (filter == 4 ? 105 : 145) : 286;
    if (filter == 2)
        return channel(color >> 16, gain) << 16 | channel(color >> 8, gain) << 8 | channel(color, gain);
    int slot = (x + (filter == 3 ? (y / 3) % 2 : filter == 5 ? y % 2 : 0)) % 3;
    int high = gain * 5 / 4, low = filter == 4 ? gain * 3 / 4 : gain * 7 / 8;
    return channel(color >> 16, slot == 0 ? high : low) << 16 |
           channel(color >> 8, slot == 1 ? high : low) << 8 | channel(color, slot == 2 ? high : low);
}
static uint32_t blend(uint32_t a, uint32_t b) {
    return ((a & 0xfefefe) >> 1) + ((b & 0xfefefe) >> 1) + (a & b & 0x010101);
}
static void filter_frame(const uint32_t *pixels, int stride, int w, int h, int filter) {
    for (int y = 0; y < 3 * h; y++) {
        float v = (y + 0.5f) * 2 / (3 * h) - 1;
        for (int x = 0; x < 3 * w; x++) {
            int sx = x / 3, sy = y / 3;
            if (filter == 5) {
                float u = (x + 0.5f) * 2 / (3 * w) - 1;
                float a = u * (1 + 0.065f * v * v), b = v * (1 + 0.08f * u * u);
                if (fabsf(a) >= 1 || fabsf(b) >= 1) {
                    effect[y][x] = 0;
                    continue;
                }
                sx = SDL_min((int)((1 + a) * w * .5f), w - 1);
                sy = SDL_min((int)((1 + b) * h * .5f), h - 1);
            }
            const uint32_t *line = pixels + stride * sy;
            uint32_t c = line[sx];
            if (filter == 3) {
                int near = SDL_clamp(sx + x % 3 - 1, 0, w - 1);
                c = blend(c, blend(c, line[near]));
            }
            effect[y][x] = tint(c, x, y, filter);
        }
    }
}

bool video_draw(SDL_Renderer *r, const PcPicture *p) {
    bool wide = p->wide_background;
    int w = wide ? PC_WIDE_W : p->width, h = p->height;
    if (w <= 0 || h <= 0)
        return true;
    const uint32_t *pixels = wide ? p->wide_rgb[0] : p->rgb[0];
    int stride = wide ? PC_WIDE_W : PC_PICTURE_W;
    int filter = settings.filter;
    int scale = filter < 2 ? 1 : 3;
    if (texture && (texture->w != w * scale || texture->h != h * scale))
        video_close();
    if (!texture) {
        texture =
            SDL_CreateTexture(r, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, w * scale, h * scale);
        if (!texture)
            return false;
        previous_filter = -1;
    }
    if (previous_filter != filter) {
        SDL_SetTextureScaleMode(texture, filter < 2 ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR);
        previous_filter = filter;
    }
    int outw, outh;
    if (!SDL_GetRenderOutputSize(r, &outw, &outh))
        return false;
    if (!outw || !outh)
        return true;
    float frame_ratio = wide                                  ? 16.f / 9
                        : settings.shape == PC_SHAPE_4_3      ? 4.f / 3
                        : settings.shape == PC_SHAPE_ORIGINAL ? 64.f / 49
                                                              : 320.f / h;
    float ratio = frame_ratio;
    if (!wide && settings.shape == PC_SHAPE_SQUARE)
        ratio = (float)w / h;
    if (!wide && settings.shape == PC_SHAPE_CORRECTED && w != 320)
        ratio = 64.f / 49;
    float height = SDL_min(outh, outw / frame_ratio);
    if (!filter && height >= h)
        height = (int)(height / h) * h;
    float width = roundf(height * ratio);
    height = roundf(height);
    // Keep the 960 x 720 overlay coordinate system but use the full drawable for video.
    float dx = 960.f / outw, dy = 720.f / outh;
    SDL_FRect dest = {floorf((outw - width) / 2) * dx, floorf((outh - height) / 2) * dy, width * dx,
                      height * dy};
    if (filter >= 2) {
        filter_frame(pixels, stride, w, h, filter);
        pixels = effect[0];
        stride = PC_WIDE_W * 3;
        w *= 3;
        h *= 3;
    }
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    return SDL_UpdateTexture(texture, NULL, pixels, stride * 4) && SDL_RenderClear(r) &&
           SDL_RenderTexture(r, texture, NULL, &dest);
}
void video_close(void) {
    if (texture)
        SDL_DestroyTexture(texture);
    texture = NULL;
}
