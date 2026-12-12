/* SPDX-License-Identifier: GPL-3.0-or-later
 * Offline diagnostic harness. No SDK, ROM or user-profile writer is linked.
 * Logged armed samples are expanded to synthetic frames, so this is not a
 * frame-accurate campaign validation. Output profiles belong to a temp folder.
 */
#include "pc_achievements_game.h"
#include <stdio.h>
#include <string.h>

static void notice(const PcAchievementDef *def, void *unused)
{
    (void)unused;
    printf("WOULD_UNLOCK %s\n", def->id);
}
int main(int argc, char **argv)
{
    PcAchievements profile;
    PcAchievementGame game;
    PcAchievementSample s;
    size_t count;
    const PcAchievementDef *defs=pc_achievements_definitions(&count);
    unsigned armed,n,clock=1;
    if (argc!=2 || pc_achievements_open(&profile,defs,count,argv[1],notice,NULL)) return 2;
    pc_achievements_game_init(&game,&profile);
    memset(&s,0,sizeof(s));
    while (scanf("%u %u %u %u %u %x %x %u %u %u %u %u %u %u %u %u",
        &s.state,&s.stage,&s.substage,&s.mode,&s.difficulty,&s.flags,&s.scene,
        &s.scene_step,&s.thrones,&s.low_thrones,&s.arena_unlocked,&s.ending,
        &s.sax_alive,&s.sax_dead,&s.assisted,&armed)==16) {
        s.player_active=s.human_input=armed;
        for(n=0;n<(s.state==6 && armed?60u:1u);++n)
            pc_achievements_game_frame(&game,&s,++clock);
        if(game.error){pc_achievements_close(&profile);return 3;}
    }
    pc_achievements_close(&profile);
    return 0;
}
