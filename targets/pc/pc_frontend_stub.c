/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "pc_frontend.h"
int pc_frontend_bootstrap(int *a,char ***v){(void)a;(void)v;return 0;}
int pc_frontend_enabled(void){return 0;}
int pc_frontend_active(void){return 0;}
int pc_frontend_started(void){return 1;}
int pc_frontend_assisted_test(void){return 0;}
int pc_frontend_widescreen(void){return 0;}
void pc_frontend_toggle_widescreen(void){}
int pc_frontend_take_qa_jump(unsigned *d){(void)d;return -1;}
void pc_frontend_qa_status(const char *s){(void)s;}
void pc_frontend_toggle(void){}
void pc_frontend_resume(void){}
void pc_frontend_bind(PcAchievements *p){(void)p;}
void pc_frontend_model_ready(void){}
void pc_frontend_notice(unsigned i){(void)i;}
int pc_frontend_side_overlay(void){return 0;}
void pc_frontend_toggle_side_overlay(void){}
void pc_frontend_draw_sides(void *r,int w,int h,int x,int gw,int top){(void)r;(void)w;(void)h;(void)x;(void)gw;(void)top;}
int pc_frontend_event(const void *e,int k){(void)e;(void)k;return 0;}
unsigned pc_frontend_take_actions(void){return 0;}
void pc_frontend_draw(void *r,const PcPicture *p,int w,int h){(void)r;(void)p;(void)w;(void)h;}
const char *pc_frontend_translate(const char *s){return s;}
const char *pc_frontend_translate_ascii(const char *s){return s;}
