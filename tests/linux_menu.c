// SPDX-License-Identifier: GPL-3.0-or-later
// Render original menu assets offline; no game code or real profile required.
#include "menu.c"
#include "video.h"
#include <assert.h>

Local local;
int pc_recomp_quiet(void) { return 0; }
void preferences_store(void) {}

int main(void) {
    SDL_Surface *s = SDL_CreateSurface(1280, 720, SDL_PIXELFORMAT_ARGB8888);
    assert(s);
    r = SDL_CreateSoftwareRenderer(s);
    assert(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    local.profile.defs = pc_achievements_definitions(&local.profile.def_count);
    logo = image("logo.png");
    wall = image("background.jpg");
    assert(logo && wall);
    for (int i = 0; i < 4; i++) {
        page = chosen = i;
        render(false, NULL);
        assert(video);
        if (i == 2)
            assert(icons[0]);
        char path[80];
        snprintf(path, sizeof path, "out/linux/menu-test-%d.png", i);
        assert(SDL_SavePNG(s, path));
    }
    page = chosen = 1;
    local.volume = 100;
    for (tab = 0; tab < GROUPS; tab++) {
        render(false, NULL);
        char name[90];
        snprintf(name, sizeof name, "out/linux/options-%d.png", tab);
        assert(SDL_SavePNG(s, name));
    }
    SDL_SetRenderLogicalPresentation(r, 960, 720, SDL_LOGICAL_PRESENTATION_STRETCH);
    static PcPicture pic;
    pic.width = 320;
    pic.height = 224;
    for (int y = 0; y < 224; y++)
        for (int x = 0; x < 320; x++)
            pic.rgb[y][x] = (x * 239 + y * 233) & 0xffffff;
    unsigned hashes[6] = {0};
    for (int k = 0; k < 6; k++) {
        settings.filter = k;
        assert(video_draw(r, &pic));
        SDL_RenderPresent(r);
        hashes[k] = SDL_crc32(0, s->pixels, s->pitch * s->h);
        for (int j = 0; j < k; j++)
            assert(hashes[j] != hashes[k]);
    }
    for (int k = 0; k < 4; k++) {
        settings.shape = k;
        pic.width = 256;
        assert(video_draw(r, &pic));
    }
    pic.wide_background = 1;
    assert(video_draw(r, &pic));
    video_close();
    puts("PASS six distinct filters, four shapes and wide frame");
    launcher_close();
    SDL_DestroyRenderer(r);
    SDL_DestroySurface(s);
}
