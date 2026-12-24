/* SPDX-License-Identifier: GPL-3.0-or-later
 * Launcher and local achievements: Cappuccin0PT.
 * Original PC port Copyright (C) 2026 Marsupial Solutions LLC.
 */
#ifndef PC_FRONTEND_H
#define PC_FRONTEND_H
#include "pc_frame.h"
#include "pc_achievements.h"
int pc_frontend_bootstrap(int *argc, char ***argv);
int pc_frontend_enabled(void);
int pc_frontend_active(void);
int pc_frontend_started(void);
void pc_frontend_toggle(void);
void pc_frontend_resume(void);
void pc_frontend_bind(PcAchievements *profile);
void pc_frontend_model_ready(void);
void pc_frontend_notice(unsigned index);
int pc_frontend_side_overlay(void);
int pc_frontend_vu_meter(void);
void pc_frontend_save_display(void);
void pc_frontend_toggle_vu_meter(void);
int pc_frontend_widescreen(void);
void pc_frontend_toggle_widescreen(void);
void pc_frontend_toggle_side_overlay(void);
void pc_frontend_draw_sides(void *renderer, int width, int height, int game_x, int game_width, int top);
int pc_frontend_event(const void *event, int menu_key);
unsigned pc_frontend_take_actions(void);
void pc_frontend_draw(void *renderer, const PcPicture *picture, int width, int height);
const char *pc_frontend_translate(const char *text);
const char *pc_frontend_translate_ascii(const char *text);
#endif
