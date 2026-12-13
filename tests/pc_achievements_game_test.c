/* SPDX-License-Identifier: GPL-3.0-or-later
 * Synthetic console-state fixtures; never loads a ROM or edits a real save.
 */
#include "pc_achievements_game.h"
#include "pc_qa.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static PcAchievements profile;
static PcAchievementGame game;
static unsigned clock_tick = 100;
static void open_profile(const char *folder, const char *name)
{
    char file[2048]; size_t count;
    const PcAchievementDef *defs = pc_achievements_definitions(&count);
    snprintf(file, sizeof(file), "%s/%s.dat", folder, name);
    assert(pc_achievements_open(&profile, defs, count, file, NULL, NULL) == 0);
    pc_achievements_game_init(&game, &profile);
}
static int unlocked(const char *id)
{
    const PcAchievementRecord *r = pc_achievements_find(&profile, id);
    return r && r->unlocked_at != 0;
}
static PcAchievementSample play(unsigned stage, unsigned difficulty)
{
    PcAchievementSample s;
    unsigned n;
    memset(&s, 0, sizeof(s));
    s.stage = stage; s.difficulty = difficulty; s.state = 6;
    static const uint32_t entry[]={0x39588,0x3b05c,0x3ec06,0x4328c,0x45552,0x47e1c,0x4b1f8,0x4d51c,0x4f3f6,0x5248a,0x561dc,0x579f4,0x5aff2,0x5d74a,0x5f324,0x61858,0x633e6,0x64e92,0x6765a,0x69800,0x6c0c2,0x6e224,0x71c40,0x73f28};
    s.scene=entry[stage-1];s.player_active = s.human_input = 1;
    for (n = 0; n < 60; ++n) pc_achievements_game_frame(&game, &s, ++clock_tick);
    return s;
}
static void clear(PcAchievementSample *s)
{
    static const uint32_t scenes[] = {
        0x03a28c,0x03c4a0,0x0408ac,0x04447c,0x0464b0,0x049e96,
        0x04bea6,0x04e222,0x051622,0x053bd6,0x056e00,0x0596e6,
        0x05c9c0,0x05e2de,0x060240,0x062ae0,0x063fb8,0x066792,
        0x0686fe,0x06b5c4,0x06d620,0x06fa64,0x07388a,0x0762a4
    };
    static const unsigned terminal[] = {10,7,6,10,14,20,8,10,9,14,8,9,17,12,26,8,8,11,21,10,11,18,7,15};
    s->scene = scenes[s->stage-1];
    s->scene_step = terminal[s->stage-1]-1;
    if (s->state == 6) pc_achievements_game_frame(&game, s, ++clock_tick);
    if (s->stage == 1) {
        s->scene = 0x03a28cu; s->scene_step = 8;
        pc_achievements_game_frame(&game, s, ++clock_tick);
    }
    s->scene_step = terminal[s->stage-1];
    s->state = 20;
    pc_achievements_game_frame(&game, s, ++clock_tick);
    assert(!game.error);
}

int main(int argc, char **argv)
{
    PcAchievementSample s;
    unsigned d, k;
    const char *names[] = {"finish_easy", "finish_hard", "finish_very_hard", "finish_paprium"};
    assert(argc == 2);
    assert(!pc_achievement_assistance_blocks(0,0,0,0));
    assert(pc_achievement_assistance_blocks(0,7,0,0));
    assert(!pc_achievement_assistance_blocks(0,7,0,1));
    assert(pc_achievement_assistance_blocks(1,7,0,1));
    assert(pc_achievement_assistance_blocks(0,7,2,1));
    assert(pc_achievement_assistance_blocks(1,0,0,1));
    for(unsigned trial=PC_QA_TRIAL_ROYALE;trial<=PC_QA_TRIAL_FUNICULUS;trial++){
        open_profile(argv[1],trial==PC_QA_TRIAL_ROYALE?"qa_royale_final":"qa_funiculus_final");
        PcAchievementGame before=game;
        assert(!pc_achievements_game_qa_route(&game,trial,0)&&!memcmp(&before,&game,sizeof(game)));
        assert(!pc_achievements_game_qa_route(&game,999,1));
        assert(pc_achievements_game_qa_route(&game,trial,1));
        assert(!game.armed&&!unlocked("route_royale")&&!unlocked("route_funiculus"));
        s=play(24,1); /* ordinary final-stage input/results detector */
        assert(!unlocked("route_royale")&&!unlocked("route_funiculus"));
        clear(&s);
        assert(unlocked(trial==PC_QA_TRIAL_ROYALE?"route_royale":"route_funiculus"));
        assert(!unlocked(trial==PC_QA_TRIAL_ROYALE?"route_funiculus":"route_royale"));
        pc_achievements_close(&profile);
    }
    open_profile(argv[1],"qa_history_reset");
    assert(pc_achievements_game_qa_route(&game,PC_QA_TRIAL_ROYALE,1));
    pc_achievements_game_reset(&game);s=play(24,1);clear(&s);
    assert(!unlocked("route_royale")&&!unlocked("route_funiculus"));pc_achievements_close(&profile);
    open_profile(argv[1], "spinal_new_low_throne"); s = play(13, 1);
    s.state = 20; pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(!unlocked("recruit_spinal"));
    s.low_thrones = s.thrones = 2;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(unlocked("recruit_spinal") && unlocked("first_throne"));
    pc_achievements_close(&profile);
    open_profile(argv[1], "spinal_old_or_wrong_throne");
    memset(&s, 0, sizeof(s)); s.low_thrones = s.thrones = 2;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    s.stage = 13; s.state = 6; s.player_active = s.human_input = 1;
    for (k = 0; k < 60; ++k) pc_achievements_game_frame(&game, &s, ++clock_tick);
    s.state = 20; s.thrones |= 4;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(!unlocked("recruit_spinal"));
    pc_achievements_close(&profile);
    open_profile(argv[1], "rondo_natural_arena"); s = play(24, 1);
    clear(&s);
    assert(!unlocked("recruit_rondo"));
    s.ending = 2; s.arena_unlocked = 1;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(unlocked("recruit_rondo"));
    pc_achievements_close(&profile);
    open_profile(argv[1],"rondo_late_commit");s=play(24,1);clear(&s);
    assert(!unlocked("recruit_rondo")&&game.arena_result_pending);
    s.state=17;s.stage=1;s.substage=24;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("recruit_rondo"));
    s.ending=2;s.arena_unlocked=1;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(unlocked("recruit_rondo"));pc_achievements_close(&profile);
    open_profile(argv[1],"rondo_loaded_late_flags");
    memset(&s,0,sizeof(s));s.state=17;s.stage=1;s.substage=24;s.scene=0x762a4;s.scene_step=15;s.ending=2;s.arena_unlocked=1;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("recruit_rondo"));pc_achievements_close(&profile);
    open_profile(argv[1],"rondo_wrong_late_context");s=play(24,1);clear(&s);
    s.state=17;s.stage=1;s.substage=23;s.ending=2;s.arena_unlocked=1;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("recruit_rondo"));pc_achievements_close(&profile);
    open_profile(argv[1], "rondo_arcade_code"); s = play(24, 1);
    s.mode = 1; s.state = 20; s.ending = 2; s.arena_unlocked = 1;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(!unlocked("recruit_rondo"));
    pc_achievements_close(&profile);
    open_profile(argv[1], "rondo_old_save");
    memset(&s, 0, sizeof(s)); s.arena_unlocked = 1;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    s.stage = 24; s.state = 6; s.player_active = s.human_input = 1;
    for (k = 0; k < 60; ++k) pc_achievements_game_frame(&game, &s, ++clock_tick);
    s.state = 20; s.ending = 2;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(!unlocked("recruit_rondo"));
    pc_achievements_close(&profile);
    open_profile(argv[1], "rondo_other_ending"); s = play(24, 1);
    s.state = 20; s.ending = 1; s.arena_unlocked = 1;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(!unlocked("recruit_rondo"));
    pc_achievements_close(&profile);
    for (d = 0; d < 4; ++d) {
        char name[30]; snprintf(name, sizeof(name), "difficulty_%u", d);
        open_profile(argv[1], name); s = play(24, d); clear(&s);
        for (k = 0; k < 4; ++k) assert(unlocked(names[k]) == (k <= d));
        assert(unlocked("boss_24") && unlocked("route_skyline"));
        pc_achievements_close(&profile);
    }
    open_profile(argv[1], "block"); s = play(1, 1);
    s.state = 18; pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(unlocked("block_888") && !unlocked("boss_01")); /* shortcut isn't a boss kill */
    pc_achievements_close(&profile);

    /* r1/r2 trace had a secret-room flag, not proof of the boss fight.
       Award the secret, never infer a boss just from that flag plus clear. */
    open_profile(argv[1], "block_live_regression"); s = play(1, 0);
    s.flags = 0x00000100u;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    s.state = 18; pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(unlocked("block_888") && unlocked("secret_block") && !unlocked("boss_01"));
    pc_achievements_close(&profile);

    open_profile(argv[1], "block_boss_sequence"); s = play(1, 0);
    s.scene = 0x03a28cu; s.scene_step = 8;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    s.scene_step = 10; s.state = 18; pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(unlocked("block_888") && unlocked("boss_01") && !unlocked("secret_block"));
    pc_achievements_close(&profile);

    open_profile(argv[1], "block_results_without_fight"); s = play(1, 0);
    s.scene=0x03a28cu; s.scene_step=10; s.state=18;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(unlocked("block_888") && !unlocked("boss_01"));
    pc_achievements_close(&profile);

    /* Real user trace: both successful results had flags 00000100/00000108,
       never the provisional 01000000 bit. Replay in disposable profiles only. */
    open_profile(argv[1], "intercom_user_trace"); s = play(2, 0);
    s.flags=0x100; s.substage=1; s.scene=0x03c4a0; s.scene_step=5;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    s.scene_step=6; pc_achievements_game_frame(&game,&s,++clock_tick);
    s.scene_step=7; pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("boss_02"));
    s.state=18; pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(unlocked("boss_02"));
    s=play(3,0); s.flags=0x108; s.substage=2; s.scene=0x0408ac;
    s.scene_step=4; pc_achievements_game_frame(&game,&s,++clock_tick);
    s.scene_step=5; pc_achievements_game_frame(&game,&s,++clock_tick);
    s.scene_step=6; pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("boss_03"));
    s.state=18; pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(unlocked("boss_03")); pc_achievements_close(&profile);

    open_profile(argv[1], "intercom_shortcut_not_boss"); s=play(2,0);
    s.scene=0x03c4a0; s.scene_step=3;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    s.scene=0x03cade; s.scene_step=17; s.state=18;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("boss_02")); pc_achievements_close(&profile);

    open_profile(argv[1], "intercom_marker_not_boss"); s=play(2,0);
    s.flags=0x01000000; s.state=18;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("boss_02")); pc_achievements_close(&profile);

    open_profile(argv[1], "intercom_incomplete_scene"); s=play(2,0);
    s.scene=0x03c4a0; s.scene_step=4;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    s.state=18; pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("boss_02")); pc_achievements_close(&profile);

    open_profile(argv[1], "block_wrong_marker"); s = play(1, 0);
    s.flags = 0x01000000u; s.state = 18;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(unlocked("block_888") && !unlocked("boss_01"));
    pc_achievements_close(&profile);

    open_profile(argv[1], "bosses");
    for (k = 1; k <= 24; ++k) {
        char id[20]; s = play(k, 2); clear(&s); snprintf(id, sizeof(id), "boss_%02u", k);
        assert(unlocked(id));
    }
    assert(unlocked("route_mid") && unlocked("route_low") && unlocked("route_underground"));
    pc_achievements_close(&profile);

    open_profile(argv[1], "loaded");
    memset(&s, 0, sizeof(s)); s.state = 20; s.stage = 24; s.difficulty = 3;
    s.flags = 0x01000003u; s.thrones = 2;
    pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(profile.record_count == 0); /* a loaded results screen is not a live clear */
    pc_achievements_close(&profile);

    open_profile(argv[1], "loaded_live");
    s.state = 6; s.stage = 17; s.substage = 5; s.flags = 0x01000003u;
    s.thrones = 2; s.player_active = s.human_input = 1;
    for (k = 0; k < 60; ++k) pc_achievements_game_frame(&game, &s, ++clock_tick);
    s.state = 18; pc_achievements_game_frame(&game, &s, ++clock_tick);
    assert(profile.record_count == 0); /* existing bits stay historical even after play */
    pc_achievements_close(&profile);

    open_profile(argv[1], "no_human_input");
    memset(&s, 0, sizeof(s)); s.state = 6; s.stage = 1; s.player_active = 1;
    for (k = 0; k < 120; ++k) pc_achievements_game_frame(&game, &s, ++clock_tick);
    clear(&s); assert(profile.record_count == 0); /* no input, even with an active actor */
    pc_achievements_close(&profile);

    open_profile(argv[1], "recruits"); s = play(17, 1); s.substage = 5; s.flags = 1; s.state = 18;
    pc_achievements_game_frame(&game, &s, ++clock_tick); assert(unlocked("recruit_lektra"));
    s = play(12, 1); s.substage = 7; s.flags = 2; s.state = 18;
    pc_achievements_game_frame(&game, &s, ++clock_tick); assert(unlocked("recruit_baba"));
    s.thrones = 2; pc_achievements_game_frame(&game, &s, ++clock_tick); assert(unlocked("first_throne"));
    pc_achievements_close(&profile);

    open_profile(argv[1], "negative"); s = play(1, 1); s.state = 19; s.flags = 0x01000000;
    pc_achievements_game_frame(&game, &s, ++clock_tick); assert(profile.record_count == 0);
    s = play(1, 1); s.mode = 1; clear(&s); assert(profile.record_count == 0);
    s = play(1, 1); s.assisted = 1; clear(&s); assert(profile.record_count == 0);
    s.assisted = 0; s = play(24, 3); clear(&s); assert(profile.record_count == 0); /* sticky */
    pc_achievements_close(&profile);

    open_profile(argv[1], "minimum"); s = play(1, 0); clear(&s); s = play(24, 3); clear(&s);
    assert(unlocked("finish_easy") && !unlocked("finish_hard"));
    pc_achievements_close(&profile);

    {
        static const unsigned path[] = {1,2,10,15,16,17,11,12,5,19,20,21,22,23,24};
        open_profile(argv[1], "royale");
        for (k = 0; k < sizeof(path)/sizeof(*path); ++k) { s = play(path[k], 2); clear(&s); }
        assert(unlocked("route_royale")); pc_achievements_close(&profile);
    }
    {
        static const unsigned path[] = {8,9,3,20,21,22,23,24};
        open_profile(argv[1], "funiculus");
        for (k = 0; k < sizeof(path)/sizeof(*path); ++k) { s = play(path[k], 2); clear(&s); }
        assert(unlocked("route_funiculus")); pc_achievements_close(&profile);
    }
    {
        static const unsigned wrong[] = {8,9,20,3,21,22,23,24};
        open_profile(argv[1], "wrong_route_order");
        for (k = 0; k < sizeof(wrong)/sizeof(*wrong); ++k) { s = play(wrong[k], 2); clear(&s); }
        assert(!unlocked("route_funiculus") && !unlocked("route_royale"));
        pc_achievements_close(&profile);
    }
    {
        static const unsigned stages[] = {1,4,5,6,10,15,19,21,8,14};
        static const unsigned masks[] = {0x100,0x200,0x8000,0x1000,0x4000,0x2000,0x400,0x800,0x20000,0x10000};
        static const char *ids[] = {"secret_block","secret_mart","secret_rooftop","secret_police","secret_park","secret_aquaworld","secret_juvenium","secret_ktv","secret_reformatory","secret_storage"};
        open_profile(argv[1], "secrets");
        for (k = 0; k < 10; ++k) {
            s = play(stages[k], 2); s.flags = masks[k];
            pc_achievements_game_frame(&game, &s, ++clock_tick);
            assert(unlocked(ids[k]));
        }
        pc_achievements_close(&profile);
        open_profile(argv[1], "old_secret_bit");
        memset(&s, 0, sizeof(s)); s.state=6; s.stage=1; s.player_active=s.human_input=1; s.flags=0x100;
        for(k=0;k<120;++k)pc_achievements_game_frame(&game,&s,++clock_tick);
        assert(!unlocked("secret_block"));
        pc_achievements_close(&profile);
        open_profile(argv[1], "wrong_secret_stage"); s=play(2,2); s.flags=0x100;
        pc_achievements_game_frame(&game,&s,++clock_tick); assert(!unlocked("secret_block"));
        pc_achievements_close(&profile);
    }
    open_profile(argv[1], "delayed_mid_throne");s=play(6,0);clear(&s);
    s.state=17;s.substage=6;pc_achievements_game_frame(&game,&s,++clock_tick);
    s.state=1;s.stage=1;s.thrones=8;pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(unlocked("first_throne")&&!unlocked("recruit_spinal"));pc_achievements_close(&profile);
    open_profile(argv[1], "delayed_low_throne");s=play(13,0);clear(&s);
    s.state=17;s.substage=13;pc_achievements_game_frame(&game,&s,++clock_tick);
    s.state=1;s.stage=1;s.thrones=s.low_thrones=8;pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(unlocked("first_throne")&&unlocked("recruit_spinal"));pc_achievements_close(&profile);
    open_profile(argv[1], "loaded_throne_no_result");s=play(6,0);
    s.state=1;s.stage=1;s.substage=6;s.thrones=8;s.scene=0x49e96;
    pc_achievements_game_frame(&game,&s,++clock_tick);assert(!unlocked("first_throne"));pc_achievements_close(&profile);
    open_profile(argv[1], "room_entry_before_input_gate");s=play(1,0);pc_achievements_game_reset(&game);
    s.scene=0x3aa64;s.flags=0;s.human_input=0;pc_achievements_game_frame(&game,&s,++clock_tick);
    s.flags=0x100;pc_achievements_game_frame(&game,&s,++clock_tick);assert(!unlocked("secret_block"));
    s.human_input=1;for(k=0;k<60;k++)pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(unlocked("secret_block"));pc_achievements_close(&profile);
    for(unsigned stage=16;stage<=20;stage+=4){char id[40];snprintf(id,sizeof(id),"sax_survival_stage_%u",stage);
        open_profile(argv[1],id);s=play(stage,2);s.sax_alive=1;pc_achievements_game_frame(&game,&s,++clock_tick);
        clear(&s);assert(unlocked("sax_pacifist"));pc_achievements_close(&profile);}
    open_profile(argv[1], "sax_survives"); s=play(10,2); s.sax_alive=1;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    s.sax_alive=0; s.state=18; pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(unlocked("sax_pacifist")); pc_achievements_close(&profile);
    open_profile(argv[1], "sax_dies"); s=play(10,2); s.sax_alive=1;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    s.sax_alive=0; s.sax_dead=1; pc_achievements_game_frame(&game,&s,++clock_tick);
    s.sax_dead=0; s.state=18; pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("sax_pacifist")); pc_achievements_close(&profile);
    open_profile(argv[1], "sax_absent"); s=play(10,0); s.state=18;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("sax_pacifist")); pc_achievements_close(&profile);
    open_profile(argv[1], "sax_failure"); s=play(10,2); s.sax_alive=1;
    pc_achievements_game_frame(&game,&s,++clock_tick); s.state=19;
    pc_achievements_game_frame(&game,&s,++clock_tick);
    assert(!unlocked("sax_pacifist")); pc_achievements_close(&profile);
    puts("PASS: 51 objectives; secret-room vs boss distinction; sax survivor/death/absence/failure; cascades, routes and persistence exclusions");
    return 0;
}
