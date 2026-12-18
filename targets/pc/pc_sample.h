// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "pt_rt.h"
#include "pc_achievements_game.h"
#include <string.h>

static inline PcAchievementSample pc_sample_game(void)
{
    PcAchievementSample s;
    unsigned i, mask = 0;
    memset(&s, 0, sizeof(s));
    s.state = pt_mem_r8(pt_ram, 0x98dc);
    s.stage = pt_mem_r8(pt_ram, 0x98e2);
    s.substage = pt_mem_r16(pt_ram, 0x98e4);
    s.mode = pt_mem_r8(pt_ram, 0x98ec);
    /* $98ED is the selected difficulty 1..4. $9985 is adaptive enemy
       difficulty and must NOT be used for completion achievements. */
    s.difficulty = pt_mem_r8(pt_ram, 0x98ed);
    s.difficulty = s.difficulty >= 1 && s.difficulty <= 4 ? s.difficulty - 1 : 99;
    s.flags = (pt_mem_r16(pt_ram, 0x98e6) << 16) | pt_mem_r16(pt_ram, 0x98e8);
    s.scene = (pt_mem_r16(pt_ram, 0x9a24) << 16) | pt_mem_r16(pt_ram, 0x9a26);
    s.scene_step = pt_mem_r8(pt_ram, 0x9b02);
    /* Current save's progress bit 14 (FF8040 + 200 + 14/8). The ROM's
       natural ending-2 routine sets it; never inspect an Arcade cheat flag. */
    s.arena_unlocked = (pt_mem_r8(pt_ram, 0x8109) & 0x40u) != 0;
    s.ending = pt_mem_r8(pt_ram, 0x98f2);
    /* Actor records: object ID at +0, signed health at +136. Sax is ID 74;
       its spawn records recur in Central Park and the other music encounters. */
    for (i = 1; i <= 15; ++i) {
        unsigned b = 0x8610 + i * 256;
        if (pt_mem_r16(pt_ram, b) == 74) {
            if ((int16_t)pt_mem_r16(pt_ram, b + 136) > 0) ++s.sax_alive;
            else ++s.sax_dead;
        }
    }
    for (i = 1; i <= 7; ++i) {
        unsigned b = 0x7068 + i * 32;
        unsigned type = pt_mem_r8(pt_ram, 0x80a8 + i * 12);
        if ((pt_mem_r8(pt_ram, b + 1) & 1u) && type >= 1 && type <= 3) {
            mask |= 1u << i;
            if (type == 1) s.low_thrones |= 1u << i;
        }
    }
    s.thrones = mask;
    for (i = 1; i <= 3; ++i) s.player_active |= pt_mem_r16(pt_ram, 0x8610 + i * 256) != 0;
    return s;
}
