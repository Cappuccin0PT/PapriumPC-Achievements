// SPDX-License-Identifier: GPL-3.0-or-later
#include "frontend.h"
#include "pc_cart.h"
#include "pc_scum.h"
#include "pc_sample.h"
#include "pc_recomp.h"
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <string.h>

Local local = {.volume = 100};
static PcAchievementGame game;
static int running;

int profile_open(const char *dir) {
    char *pref = NULL;
    if (!dir || !*dir)
        dir = pref = SDL_GetPrefPath("Cappuccin0PT", "PapriumPC-Achievements");
    if (!dir || strlen(dir) >= sizeof local.directory || !SDL_CreateDirectory(dir)) {
        SDL_free(pref);
        return 0;
    }
    strcpy(local.directory, dir);
    SDL_free(pref);
    char path[1024];
    snprintf(path, sizeof path, "%s/conquistas.dat", local.directory);
    snprintf(local.save_path, sizeof local.save_path, "%s/paprium.sav", local.directory);
    snprintf(local.settings, sizeof local.settings, "%s/linux_ui.cfg", local.directory);
    size_t count;
    const PcAchievementDef *defs = pc_achievements_definitions(&count);
    if (pc_achievements_open(&local.profile, defs, count, path, notify_unlock, NULL)) {
        fprintf(stderr, "%s\n", local.profile.error);
        return 0;
    }
    long size = pc_save_load(local.save_path, local.save);
    if (size < 0 && size != PC_SAVE_NO_FILE) {
        fprintf(stderr, "Cannot load %s. File left untouched.\n", local.save_path);
        pc_achievements_close(&local.profile);
        return 0;
    }
    local.loaded = size > 0;
    FILE *f = fopen(local.settings, "r");
    if (f) {
        settings_read(f);
        fclose(f);
    }
    printf("Data: %s | save=%ld | achievements=%zu\n", local.directory, size, count);
    return 1;
}

void preferences_store(void) {
    char temp[1050];
    snprintf(temp, sizeof temp, "%s.tmp", local.settings);
    FILE *f = fopen(temp, "w");
    if (!f) {
        perror(temp);
        return;
    }
    int ok = settings_write(f);
    if (fclose(f) || !ok || rename(temp, local.settings))
        perror(local.settings);
}

void profile_start(void) {
    pc_achievements_game_init(&game, &local.profile);
    pc_recomp_start(&local.profile, local.loaded);
    running = 1;
}

int profile_save(void) {
    uint8_t now[PC_SAVE_BYTES];
    pc_cart_save_copy(now, sizeof now);
    if (memcmp(now, local.save, sizeof now)) {
        if (pc_save_replace(local.save_path, now)) {
            if (!local.write_error)
                fprintf(stderr, "Cannot save %s\n", local.save_path);
            local.write_error = 1;
            return 0;
        }
        memcpy(local.save, now, sizeof now);
    } else if (local.write_error)
        pc_save_forget_temp(local.save_path);
    local.write_error = 0;
    return 1;
}

void profile_frame(unsigned input) {
    PcAchievementSample sample = pc_sample_game();
    sample.human_input = !!input;
    sample.assisted = pc_achievement_assistance_blocks(0, pc_scum_cheats(), pc_scum_stage_served());
    if (sample.assisted)
        pc_recomp_assisted();
    if (!game.error) {
        pc_achievements_game_frame(&game, &sample, time(NULL));
        if (game.error)
            fprintf(stderr, "%s\n", local.profile.error);
    }
    pc_recomp_frame();
    profile_save();
}

void profile_close(void) {
    if (running)
        pc_recomp_shutdown();
    pc_achievements_close(&local.profile);
}

void profile_reset(void) {
    if (running)
        pc_achievements_game_reset(&game);
}
void profile_assist(void) {
    if (running) {
        pc_recomp_assisted();
        pc_achievements_assisted(&local.profile);
    }
}
