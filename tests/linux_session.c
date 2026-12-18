// SPDX-License-Identifier: GPL-3.0-or-later
// Link only into the integration test. Exercise normal menu events with a private temporary profile.
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "frontend.h"
#include "pc_cart.h"
#include "pc_addons.h"

extern int player_main(int argc, char **argv);
extern bool __real_SDL_RenderPresent(SDL_Renderer *renderer);
static int frames, paused;
bool __wrap_SDL_RenderPresent(SDL_Renderer *renderer) {
    bool ok = __real_SDL_RenderPresent(renderer);
    int w, h;
    SDL_RendererLogicalPresentation mode;
    SDL_GetRenderLogicalPresentation(renderer, &w, &h, &mode);
    if (frames == 48 && w != 960)
        paused = 0;
    if (frames == 42 && w == 1280)
        paused = 1;
    SDL_Event e;
    SDL_zero(e);
    e.key.down = true;
    e.type = SDL_EVENT_KEY_DOWN;
    static const SDL_Scancode sequence[] = {
        [1] = SDL_SCANCODE_DOWN,  SDL_SCANCODE_RETURN,     SDL_SCANCODE_E,          SDL_SCANCODE_RIGHT,
        SDL_SCANCODE_E,           SDL_SCANCODE_LEFT,       SDL_SCANCODE_ESCAPE,     SDL_SCANCODE_UP,
        SDL_SCANCODE_RETURN,      [40] = SDL_SCANCODE_F10, [45] = SDL_SCANCODE_F10, [70] = SDL_SCANCODE_F10,
        SDL_SCANCODE_DOWN,        SDL_SCANCODE_RETURN,     SDL_SCANCODE_Q,          SDL_SCANCODE_DOWN,
        SDL_SCANCODE_RIGHT,       SDL_SCANCODE_DOWN,       SDL_SCANCODE_RIGHT,      SDL_SCANCODE_DOWN,
        SDL_SCANCODE_RIGHT,       SDL_SCANCODE_E,          SDL_SCANCODE_DOWN,       SDL_SCANCODE_RETURN,
        [360] = SDL_SCANCODE_F10, SDL_SCANCODE_DOWN,       SDL_SCANCODE_RETURN,     SDL_SCANCODE_DOWN,
        SDL_SCANCODE_DOWN,        SDL_SCANCODE_RETURN};
    ++frames;
    if (frames == 10 || frames == 83 || frames == 100 || frames == 430)
        fprintf(stderr, "Present %d at %llu ms\n", frames, (unsigned long long)SDL_GetTicks());
    if (frames == 60)
        pc_cart_save_test_change();
    if (frames == 100)
        assert(pc_addons_brain_ready() && pc_addons_machine()->x32);
    if (frames == 430)
        e.type = SDL_EVENT_QUIT;
    else if (frames < SDL_arraysize(sequence) && sequence[frames])
        e.key.scancode = sequence[frames];
    else
        return ok;
    assert(SDL_PushEvent(&e));
    return ok;
}
int main(void) {
    unsetenv("RL_SESSION");
    unsetenv("RL_ACH_TEST");
    char dir[] = "/tmp/paprium-test-XXXXXX";
    assert(mkdtemp(dir));
    char *args[] = {"Paprium", "--frontend", "--frontend-data", dir, NULL};
    int result = player_main(4, args);
    fprintf(stderr, "result=%d presents=%d volume=%d\n", result, frames, local.volume);
    if (!paused || result || frames < 430 || frames > 432 || local.volume != 75)
        return 1;
    local.volume = 0;
    assert(profile_open(dir));
    assert(local.volume == 75 && settings.wide && settings.console.cpumate);
    assert(local.loaded);
    profile_close();
    puts("PASS native menu, settings, game, pause, resume, save and reload");
    return result;
}
extern SDL_Window *__real_SDL_CreateWindow(const char *, int, int, SDL_WindowFlags);
SDL_Window *__wrap_SDL_CreateWindow(const char *s, int w, int h, SDL_WindowFlags flags) {
    return __real_SDL_CreateWindow(s, w, h, getenv("TEST_SOFTWARE") ? 0 : flags);
}
extern SDL_Renderer *__real_SDL_CreateRenderer(SDL_Window *, const char *);
SDL_Renderer *__wrap_SDL_CreateRenderer(SDL_Window *w, const char *s) {
    return __real_SDL_CreateRenderer(w, getenv("TEST_SOFTWARE") ? "software" : s);
}
