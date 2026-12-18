// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <SDL3/SDL.h>
#include "pc_achievements_game.h"
#include "pc_save.h"
#include "pc_io.h"

typedef struct {
    int volume, english, fullscreen, muted;
    PcAchievements profile;
    char directory[960], save_path[1024], settings[1024];
    uint8_t save[PC_SAVE_BYTES];
    int loaded, write_error;
} Local;
extern Local local;
int profile_open(const char *dir);
void profile_start(void);
void profile_frame(unsigned input);
int profile_save(void);
void profile_close(void);
void preferences_store(void);
void notify_unlock(const PcAchievementDef *def, void *unused);
void devices_event(const SDL_Event *event);
unsigned devices_read(int player);
const char *device_name(int player);
void devices_close(void);
int launcher(SDL_Window *window, SDL_Renderer *renderer, SDL_AudioStream *audio, bool paused, int test);
void notices(SDL_Renderer *renderer);
void launcher_close(void);

#include "pc_scum.h"
#include "pc_console.h"
enum { GAME, VIDEO, SOUND, SCUM, CONSOLE, GROUPS };
enum { PLAY = 1, SOFT_RESET, CONSOLE_RESET, PAUSE_GAME };
typedef struct {
    int wide, filter, shape, limits, renderer, vsync;
    int health, pills, lives, six[3];
    PcArcade arcade;
    PcConsole console;
} Settings;
extern Settings settings;
extern const char *const drivers[3];
typedef struct {
    const char *key, *pt, *en;
    int *value, count;
    const char *const *labels;
    int reboot;
} Option;
const Option *options(int group, int *count);
void settings_read(FILE *f);
int settings_write(FILE *f);
unsigned cheats(void);
void profile_reset(void);
void profile_assist(void);
void pause_overlay(SDL_Renderer *renderer);
