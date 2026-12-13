/* SPDX-License-Identifier: GPL-3.0-or-later
 * Paprium 8 MiB ROM observer. Addresses are facts from local investigation, not ROM data.
 * Results must follow observed human-controlled gameplay; flags present in loaded saves
 * are baselined. No ROM/save memory is changed. See tests and ACHIEVEMENTS_MAPPING.txt.
 */
#include "pc_achievements_game.h"
#include "pc_qa.h"
#include <stdio.h>
#include <string.h>

#define B(n, name) {"boss_" n, "boss_" n, "Boss: " name, 1, 1}
static const PcAchievementDef definitions[] = {
    B("01", "Block 888"), B("02", "Intercom"), B("03", "MTS"), B("04", "Bion Mart"),
    B("05", "Roof-Top"), B("06", "Police HQ"), B("07", "Ice Factory"), B("08", "Reformatory"),
    B("09", "Sanophix PU"), B("10", "Central Park"), B("11", "Green Cross"), B("12", "The Docks"),
    B("13", "Golden Of Seas"), B("14", "Deep Storage"), B("15", "Aquaworld"), B("16", "Blue Bar"),
    B("17", "Powder-Zone"), B("18", "Bhopal B-2"), B("19", "Juvenium"), B("20", "Sky Spa"),
    B("21", "Digniti KTV"), B("22", "The Vault"), B("23", "Sanophix Labs"), B("24", "The Solarium"),
    {"route_mid", "route_mid", "Route: Mid-Levels", 1, 1},
    {"route_low", "route_low", "Route: Low Levels", 1, 1},
    {"route_underground", "route_underground", "Route: Underground", 1, 1},
    {"route_skyline", "route_skyline", "Route: Skyline", 1, 1},
    {"route_royale", "route_royale", "Route: Royale A", 1, 1},
    {"route_funiculus", "route_funiculus", "Route: Funiculus", 1, 1},
    {"finish_easy", "finish_easy", "Finish: Easy", 1, 1},
    {"finish_hard", "finish_hard", "Finish: Hard", 1, 1},
    {"finish_very_hard", "finish_very_hard", "Finish: Very Hard", 1, 1},
    {"finish_paprium", "finish_paprium", "Finish: Paprium", 1, 1},
    {"block_888", "block_888", "Clear Block 888", 1, 1},
    {"recruit_lektra", "recruit_lektra", "Recruit L.Ektra", 1, 1},
    {"recruit_baba", "recruit_baba", "Recruit Ba Ba", 1, 1},
    {"first_throne", "first_throne", "The First Throne", 1, 1},
    {"secret_block", "secret_block", "Secret: Door by the Stairs", 1, 1},
    {"secret_mart", "secret_mart", "Secret: Discount Store", 1, 1},
    {"secret_rooftop", "secret_rooftop", "Secret: Rooftop Ladder", 1, 1},
    {"secret_police", "secret_police", "Secret: Police Hideaway", 1, 1},
    {"secret_park", "secret_park", "Secret: Beyond the Wall", 1, 1},
    {"secret_aquaworld", "secret_aquaworld", "Secret: Beneath the Glass", 1, 1},
    {"secret_juvenium", "secret_juvenium", "Secret: Hidden Ward", 1, 1},
    {"secret_ktv", "secret_ktv", "Secret: VIP Entrance", 1, 1},
    {"secret_reformatory", "secret_reformatory", "Secret: Streets of Nostalgia", 1, 1},
    {"secret_storage", "secret_storage", "Secret: Forgotten Desert", 1, 1},
    {"sax_pacifist", "sax_pacifist", "Let the Sax Play", 1, 1},
    {"recruit_spinal", "recruit_spinal", "Unlock Spinal", 1, 1},
    {"recruit_rondo", "recruit_rondo", "Unlock Rondo: Arena", 1, 1}
};
#undef B
static const unsigned royale[]={1,2,10,15,16,17,11,12,5,19,20,21,22,23,24};
static const unsigned funiculus[]={8,9,3,20,21,22,23,24};

const PcAchievementDef *pc_achievements_definitions(size_t *n)
{
    *n = sizeof(definitions) / sizeof(*definitions);
    return definitions;
}
const char *pc_achievement_category(size_t i) { return i < 24 ? "Bosses" : i < 30 ? "Routes" : i < 34 ? "Difficulties" : i < 38 || i >= 49 ? "Milestones" : i < 48 ? "Secrets" : "Challenges"; }
int pc_achievement_assistance_blocks(unsigned scripted, unsigned cheats, unsigned forced_stage, int isolated_test)
{
    return scripted || forced_stage || (cheats && !isolated_test);
}

void pc_achievements_game_init(PcAchievementGame *g, PcAchievements *a)
{
    memset(g, 0, sizeof(*g));
    g->profile = a;
    g->min_difficulty = 3;
}
void pc_achievements_game_reset(PcAchievementGame *g)
{
    PcAchievements *a = g->profile;
    pc_achievements_game_init(g, a);
}

int pc_achievements_game_qa_route(PcAchievementGame *g,unsigned trial,int isolated)
{
    if(!g || !g->profile || !g->profile->open || !isolated ||
       trial<PC_QA_TRIAL_RONDO || trial>PC_QA_TRIAL_FUNICULUS)return 0;
    pc_achievements_game_reset(g);
    if(trial==PC_QA_TRIAL_ROYALE){
        g->path_count=sizeof(royale)/sizeof(*royale)-1;memcpy(g->path,royale,g->path_count*sizeof(*royale));
    }else if(trial==PC_QA_TRIAL_FUNICULUS){
        g->path_count=sizeof(funiculus)/sizeof(*funiculus)-1;memcpy(g->path,funiculus,g->path_count*sizeof(*funiculus));
    }
    return 1;
}

static void emit(PcAchievementGame *g, const char *event, uint64_t timestamp)
{
    (void)timestamp;
    if (g->pending_count < 16) snprintf(g->pending[g->pending_count++], PC_ACH_ID_MAX + 1, "%s", event);
    else g->error = 1;
}

static int suffix(const PcAchievementGame *g, const unsigned *path, unsigned n)
{
    return g->path_count >= n && !memcmp(g->path + g->path_count - n, path, n * sizeof(*path));
}

static void flush_events(PcAchievementGame *g, uint64_t timestamp)
{
    const char *events[16];
    for (unsigned i=0;i<g->pending_count;i++) events[i]=g->pending[i];
    if (g->pending_count && pc_achievements_events(g->profile,events,g->pending_count,0,timestamp)<0) g->error=1;
}

static int live_stage_scene(const PcAchievementSample *s)
{
    static const uint32_t starts[]={0x39588,0x3b05c,0x3ec06,0x4328c,0x45552,0x47e1c,0x4b1f8,0x4d51c,0x4f3f6,0x5248a,0x561dc,0x579f4,0x5aff2,0x5d74a,0x5f324,0x61858,0x633e6,0x64e92,0x6765a,0x69800,0x6c0c2,0x6e224,0x71c40,0x73f28,0x76a00};
    return s->stage>=1 && s->stage<=24 && s->scene>=starts[s->stage-1] && s->scene<starts[s->stage];
}

/* Main stage-ending scene and its successful-results step in the supported
 * 8 MiB image. These addresses/step numbers are observed interface facts, not
 * ROM code. Each listed terminal case calls the game's results routine.
 * A live earlier step must also be observed: a loaded results screen, secret
 * exit, recruitment passage or the old provisional world-flag bit is not proof
 * of defeating this stage's final encounter. Alternate scenes stay excluded
 * until separately mapped. Complete campaign playtesting is still required. */
static int main_boss_scene(const PcAchievementSample *s, int results)
{
    static const struct { uint32_t scene; unsigned terminal; } stages[] = {
        {0x03a28c,10}, {0x03c4a0,7}, {0x0408ac,6}, {0x04447c,10},
        {0x0464b0,14}, {0x049e96,20}, {0x04bea6,8}, {0x04e222,10},
        {0x051622,9}, {0x053bd6,14}, {0x056e00,8}, {0x0596e6,9},
        {0x05c9c0,17}, {0x05e2de,12}, {0x060240,26}, {0x062ae0,8},
        {0x063fb8,8}, {0x066792,11}, {0x0686fe,21}, {0x06b5c4,10},
        {0x06d620,11}, {0x06fa64,18}, {0x07388a,7}, {0x0762a4,15}
    };
    unsigned terminal;
    if (!s->stage || s->stage > sizeof(stages)/sizeof(*stages) ||
        s->scene != stages[s->stage-1].scene) return 0;
    terminal = stages[s->stage-1].terminal;
    /* The Solarium's alternate ending shares the same results case. */
    if (results) return s->scene_step == terminal || (s->stage == 24 && s->scene_step == 18);
    if (s->stage == 1) return s->scene_step >= 8 && s->scene_step <= terminal;
    return s->scene_step < terminal;
}

void pc_achievements_game_frame(PcAchievementGame *g, const PcAchievementSample *s, uint64_t timestamp)
{
    static const char *const difficulty_events[] = {"finish_easy", "finish_hard", "finish_very_hard", "finish_paprium"};
    unsigned flags = s->flags & 3u;
    static const struct { unsigned stage; uint32_t mask; const char *event; } secrets[] = {
        {1,0x100u,"secret_block"}, {4,0x200u,"secret_mart"},
        {5,0x8000u,"secret_rooftop"}, {6,0x1000u,"secret_police"},
        {10,0x4000u,"secret_park"}, {15,0x2000u,"secret_aquaworld"},
        {19,0x400u,"secret_juvenium"}, {21,0x800u,"secret_ktv"},
        {8,0x20000u,"secret_reformatory"}, {14,0x10000u,"secret_storage"}
    };
    int results = s->state == 18 || s->state == 20;
    if (!g->profile || !g->profile->open) return;
    g->pending_count = 0;
    if (s->assisted) pc_achievements_assisted(g->profile);
    /* Accepting a route throne commits AFTER results, in loader/title state,
       with stage already reset to 1. Keep only the observed winning context.
       The user's Mid/Low traces retain the terminal scene and section N. */
    if (g->throne_result_stage && s->mode==0 &&
        (s->state==17 || s->state==1) && s->scene==g->throne_result_scene &&
        s->substage==g->throne_result_stage) {
        if (s->thrones & ~g->throne_result_mask) emit(g,"first_throne",timestamp);
        if (g->throne_result_stage==13 && (s->low_thrones & ~g->throne_result_low)) emit(g,"recruit_spinal",timestamp);
        flush_events(g,timestamp);
        g->pending_count=0;
    }
    /* The game commits ending 2 / Arena during the following loader, after
       stage resets to 1. Retain only an observed successful Solarium result;
       the supported transition retains final scene/step and section 24. */
    if(g->arena_result_pending && !g->arena_result_before && s->mode==0 &&
       (s->state==17 || s->state==1) && s->substage==24 &&
       s->scene==0x0762a4 && (s->scene_step==15 || s->scene_step==18) &&
       s->ending==2 && s->arena_unlocked){
        emit(g,"recruit_rondo",timestamp);flush_events(g,timestamp);
        g->pending_count=0;g->arena_result_pending=0;
    }
    /* A menu, another game mode or reset breaks the observed attempt. Never infer
       an award from a save's bits, another mode's results or a demo. */
    if (s->mode != 0 || s->difficulty > 3 || !s->stage || s->stage > 24 ||
        s->state < 6 || s->state == 19 || s->state == 21) {
        pc_achievements_game_reset(g);
        g->flags_before = flags;
        g->world_flags_before = s->flags;
        g->thrones_before = s->thrones;
        g->low_thrones_before = s->low_thrones;
        g->arena_before = s->arena_unlocked;
        g->baseline = 1;
        return;
    }
    if (!g->baseline) {
        g->flags_before = flags;
        g->world_flags_before = s->flags;
        g->thrones_before = s->thrones;
        g->low_thrones_before = s->low_thrones;
        g->arena_before = s->arena_unlocked;
        g->baseline = 1;
    }
    if (s->state == 6 && s->player_active) {
        if (g->stage != s->stage || g->cleared) {
            g->stage = s->stage;
            g->frames = g->input_seen = g->armed = g->cleared = g->boss_seen = 0;
            g->sax_seen = g->sax_failed = 0;
            g->secret_edges = 0;
            g->flags_before = flags;
            g->world_flags_before = s->flags;
            g->thrones_before = s->thrones;
            g->low_thrones_before = s->low_thrones;
            g->arena_before = s->arena_unlocked;
            if (!g->path_count || g->path[g->path_count - 1] != s->stage) {
                if (g->path_count == 40) g->path_count = 0;
                g->path[g->path_count++] = s->stage;
            }
        }
        if (g->frames < 60) ++g->frames;
        g->input_seen |= s->human_input != 0;
        if (g->frames >= 60 && g->input_seen) g->armed = 1;
        if (s->difficulty < g->min_difficulty) g->min_difficulty = s->difficulty;
        if (g->armed && live_stage_scene(s)) {
            if (s->sax_alive) g->sax_seen = 1;
            if (s->sax_dead) g->sax_failed = 1;
        }
    }
    /* A room's initializer can set its entry flag before the one-second input
       gate opens. Remember only fresh edges seen in this live attempt. */
    if (s->state==6 && s->stage==g->stage && live_stage_scene(s))
        g->secret_edges |= s->flags & ~g->world_flags_before;
    if (g->armed && s->stage == g->stage) {
        if (s->state == 6 && main_boss_scene(s, 0)) g->boss_seen = 1;
        if (s->state == 6) {
            size_t i;
            for (i = 0; i < sizeof(secrets)/sizeof(*secrets); ++i)
                if (s->stage == secrets[i].stage && (s->flags & secrets[i].mask) && (g->secret_edges & secrets[i].mask)) {
                    emit(g, secrets[i].event, timestamp);
                    g->secret_edges &= ~secrets[i].mask;
                }
        }
        if (live_stage_scene(s) && s->sax_dead) g->sax_failed = 1;
        if (results) {
            if(s->stage==24 && g->boss_seen && main_boss_scene(s,1) && !g->arena_result_pending){
                g->arena_result_pending=1;g->arena_result_before=g->arena_before;
            }
            if (!g->throne_result_stage && g->boss_seen && main_boss_scene(s,1) &&
                (s->stage==6 || s->stage==13 || s->stage==18)) {
                g->throne_result_stage=s->stage;g->throne_result_scene=s->scene;
                g->throne_result_mask=s->thrones;g->throne_result_low=s->low_thrones;
            }
            /* The requested Spinal objective includes accepting the Low Levels
               throne after Pang. Do not infer this from a loaded character list. */
            if (s->stage == 13 && (s->low_thrones & ~g->low_thrones_before))
                emit(g, "recruit_spinal", timestamp);
            /* Save flag 14 is set by the natural bad-ending result routine.
               The Arcade selection code cannot satisfy this Original-mode edge. */
            if (s->stage == 24 && g->boss_seen && main_boss_scene(s,1) &&
                s->ending == 2 && s->arena_unlocked && !g->arena_before){
                emit(g, "recruit_rondo", timestamp);
                g->arena_result_pending=0;
            }
            if ((flags & 1u) && !(g->flags_before & 1u) && s->stage == 17 && s->substage == 5)
                emit(g, "recruit_lektra", timestamp);
            if ((flags & 2u) && !(g->flags_before & 2u) && s->stage == 12 && s->substage == 7)
                emit(g, "recruit_baba", timestamp);
            if (s->thrones & ~g->thrones_before) emit(g, "first_throne", timestamp);
            if (!g->cleared) {
                if (s->stage == 1) emit(g, "block_888", timestamp);
                if (g->sax_seen && !g->sax_failed) emit(g, "sax_pacifist", timestamp);
                if (g->boss_seen && main_boss_scene(s, 1)) {
                    char event[20];
                    snprintf(event, sizeof(event), "boss_%02u", s->stage);
                    emit(g, event, timestamp);
                    if (s->stage == 6) emit(g, "route_mid", timestamp);
                    if (s->stage == 13) emit(g, "route_low", timestamp);
                    if (s->stage == 18) emit(g, "route_underground", timestamp);
                    if (s->stage == 24) {
                        unsigned d = g->min_difficulty;
                        if (s->difficulty < d) d = s->difficulty;
                        emit(g, "route_skyline", timestamp);
                        if (suffix(g, royale, sizeof(royale)/sizeof(*royale))) emit(g, "route_royale", timestamp);
                        if (suffix(g, funiculus, sizeof(funiculus)/sizeof(*funiculus))) emit(g, "route_funiculus", timestamp);
                        while (1) {
                            emit(g, difficulty_events[d], timestamp);
                            if (!d--) break;
                        }
                    }
                }
                g->cleared = 1;
            }
        }
    }
    g->flags_before = flags;
    g->world_flags_before = s->flags;
    g->thrones_before = s->thrones;
    g->low_thrones_before = s->low_thrones;
    g->arena_before = s->arena_unlocked;
    flush_events(g,timestamp);
}
