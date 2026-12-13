/* SPDX-License-Identifier: GPL-3.0-or-later
 * Game-specific RecompAchievements adapter by Cappuccin0PT. */
#ifndef PC_RECOMP_H
#define PC_RECOMP_H
#include "pc_achievements.h"
void pc_recomp_start(PcAchievements *profile, int loaded_save);
void pc_recomp_frame(void);
void pc_recomp_assisted(void);
void pc_recomp_teleport(void);
void pc_recomp_simulated_prerequisites(void);
int pc_recomp_quiet(void);
void pc_recomp_shutdown(void);
#endif
