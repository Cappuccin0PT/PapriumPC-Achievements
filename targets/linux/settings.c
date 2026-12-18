// SPDX-License-Identifier: GPL-3.0-or-later
#include "frontend.h"
#include "pc_config.h"
#include <string.h>

Settings settings = {.filter = 1, .limits = 1, .six = {1, 1, 1}};
const char *const drivers[] = {"vulkan", "opengl", "software"};
static const char *const engines[] = {"Vulkan", "OpenGL", "Software"};
static const char *const filters[] = {"Off",         "Sharp pixels", "Scanlines",
                                      "Consumer TV", "PVM / BVM",    "Curved TV"};
static const char *const shapes[] = {"4:3", "Square pixels", "Original", "Corrected"};
static const char *const consoles[] = PC_CONSOLE_TITLES, *const cds[] = PC_MEGACD_TITLES;
static const char *const modes[] = {"Off", "On", "Multiplayer", "Stick Only"};
static const char *const coins[] = {"1 coin / 1 credit", "2 coins / 1 credit", "Inf. credits (0012)"};
static const char *const languages[] = {"Português", "English"};
#define OPT(key, pt, en, ptr, n, values, reset) {key, pt, en, &ptr, n, values, reset}
static const Option game[] = {{NULL, "Pausa", "Pause", NULL, PAUSE_GAME, NULL, 0},
                              {NULL, "Reiniciar jogo", "Soft Reset", NULL, SOFT_RESET, NULL, 0},
                              {NULL, "Reset da consola", "Console Reset", NULL, CONSOLE_RESET, NULL, 0},
                              OPT("english", "Idioma", "Language", local.english, 2, languages, 0),
                              {NULL, "Sair", "Quit", NULL, 0, NULL, 0}};
static const Option video[] = {
    OPT("wide", "Cenários 16:9", "16:9 scenery", settings.wide, 2, NULL, 0),
    OPT("filter", "Filtro de imagem", "Picture filter", settings.filter, 6, filters, 0),
    OPT("fullscreen", "Ecrã inteiro", "Fullscreen", local.fullscreen, 2, NULL, 0),
    OPT("shape", "Proporção", "Aspect ratio", settings.shape, 4, shapes, 0),
    OPT("limits", "Limites de sprites", "Cart sprite limits", settings.limits, 2, NULL, 0),
    OPT("renderer", "Renderizador", "Renderer", settings.renderer, 3, engines, 2),
    OPT("vsync", "VSync", "VSync", settings.vsync, 2, NULL, 0)};
static const Option sound[] = {OPT("volume", "Volume", "Volume", local.volume, 4, NULL, 0),
                               OPT("muted", "Silêncio", "Mute", local.muted, 2, NULL, 0)};
static const Option scum[] = {
    OPT("health", "Saúde", "Health", settings.health, 2, NULL, 0),
    OPT("pills", "Comprimidos", "Pills", settings.pills, 2, NULL, 0),
    OPT("lives", "Vidas", "Lives", settings.lives, 2, NULL, 0),
    OPT("arcade", "Modo Arcade", "Arcade Mode", settings.arcade.mode, PC_ARCADE_MODES, modes, 1),
    OPT("coins", "Créditos", "Arcade Coins", settings.arcade.coins, PC_COINS_SETTINGS, coins, 1),
    OPT("attract", "Só demonstração", "Attract Only", settings.arcade.attract, 2, NULL, 1),
    OPT("stage", "Fase Arcade", "Arcade stage", settings.arcade.stage, PC_ARCADE_STAGES + 1, NULL, 0),
    OPT("six1", "6 botões • P1", "6 buttons • P1", settings.six[0], 2, NULL, 0),
    OPT("six2", "6 botões • P2", "6 buttons • P2", settings.six[1], 2, NULL, 0),
    OPT("six3", "6 botões • P3", "6 buttons • P3", settings.six[2], 2, NULL, 0),
    OPT("three", "3 jogadores", "3-Player Mode", settings.arcade.three_players, 2, NULL, 1)};
static const Option console[] = {
    OPT("console", "Consola", "Console", settings.console.console, PC_CONSOLES, consoles, 1),
    OPT("megacd", "Unidade Mega CD", "Mega CD unit", settings.console.megacd, PC_MEGACDS, cds, 1),
    OPT("32x", "32X", "32X", settings.console.x32, 2, NULL, 1),
    OPT("cpumate", "CPU MATE", "CPU MATE", settings.console.cpumate, 2, NULL, 1)};
const Option *options(int group, int *count) {
    static const Option *const menus[] = {game, video, sound, scum, console};
    static const int sizes[] = {SDL_arraysize(game), SDL_arraysize(video), SDL_arraysize(sound),
                                SDL_arraysize(scum), SDL_arraysize(console)};
    *count = sizes[group];
    return menus[group];
}

unsigned cheats(void) {
    return (settings.health ? PC_CHEAT_HEALTH : 0) | (settings.pills ? PC_CHEAT_PILLS : 0) |
           (settings.lives ? PC_CHEAT_LIVES : 0);
}
void settings_read(FILE *f) {
    char line[128], key[48];
    int v;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "%47[^=]=%d", key, &v) != 2)
            continue;
        for (int g = 0; g < GROUPS; g++) {
            int n;
            const Option *a = options(g, &n);
            for (int i = 0; i < n; i++)
                if (a[i].key && !strcmp(key, a[i].key)) {
                    if (a[i].value == &local.volume) {
                        if (v == 0)
                            local.muted = 1;
                        local.volume = ((SDL_clamp(v, 25, 100) + 12) / 25) * 25;
                    } else if (v >= 0 && v < a[i].count)
                        *a[i].value = v;
                }
        }
    }
}
int settings_write(FILE *f) {
    for (int g = 0; g < GROUPS; g++) {
        int n;
        const Option *a = options(g, &n);
        for (int i = 0; i < n; i++)
            if (a[i].key && fprintf(f, "%s=%d\n", a[i].key, *a[i].value) < 0)
                return 0;
    }
    return 1;
}
