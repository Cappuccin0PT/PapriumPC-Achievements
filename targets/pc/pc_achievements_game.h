/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef PC_ACHIEVEMENTS_GAME_H
#define PC_ACHIEVEMENTS_GAME_H
#include "pc_achievements.h"

/* A read-only view of the supported game's current state, in console byte order.
 * State 6: live stage; 18/20: successful results; 19: failure; mode 0: Original.
 * The ROM-specific reader is in pc_main.c. Synthetic tests supply this view directly.
 */
typedef struct PcAchievementSample {
    unsigned state, stage, substage, mode, difficulty;
    uint32_t flags;
    unsigned thrones, player_active, human_input, assisted;
    uint32_t scene;
    unsigned scene_step, sax_alive, sax_dead;
    unsigned low_thrones, arena_unlocked, ending;
} PcAchievementSample;

typedef struct PcAchievementGame {
    PcAchievements *profile;
    unsigned stage, frames, input_seen, armed, cleared, boss_seen;
    unsigned min_difficulty, flags_before, thrones_before, baseline;
    uint32_t world_flags_before;
    uint32_t secret_edges;
    unsigned sax_seen, sax_failed;
    unsigned low_thrones_before, arena_before;
    unsigned throne_result_stage, throne_result_mask, throne_result_low;
    uint32_t throne_result_scene;
    unsigned arena_result_pending, arena_result_before;
    unsigned path[40], path_count;
    char pending[16][PC_ACH_ID_MAX + 1];
    unsigned pending_count;
    int error;
} PcAchievementGame;

const PcAchievementDef *pc_achievements_definitions(size_t *count);
const char *pc_achievement_category(size_t index);
int pc_achievement_assistance_blocks(unsigned scripted, unsigned cheats, unsigned forced_stage, int isolated_test);
void pc_achievements_game_init(PcAchievementGame *, PcAchievements *);
void pc_achievements_game_reset(PcAchievementGame *);
/* Seeds only simulated earlier route history in an explicitly isolated trial.
 * Does not arm play, invent a clear/ending or emit/persist any event. */
int pc_achievements_game_qa_route(PcAchievementGame *,unsigned trial,int isolated);
void pc_achievements_game_frame(PcAchievementGame *, const PcAchievementSample *, uint64_t);
#endif
