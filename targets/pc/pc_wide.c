/* SPDX-License-Identifier: GPL-3.0-or-later
 * Launcher enhancements: Cappuccin0PT. Interface facts, no game asset bytes. */
#include "pc_wide.h"
static unsigned rb(const uint8_t *r,unsigned a){return r[a^1u];}
static unsigned rw(const uint8_t *r,unsigned a){return rb(r,a)*256u+rb(r,a+1);}
int pc_wide_prepare(PrWideMap *out,const uint8_t ram[65536],const uint8_t *workspace,uint32_t bytes)
{
    unsigned base=rw(ram,0x997c);
    if(!workspace || bytes<32768 || rb(ram,0x98dc)!=6 || (base!=0xc000 && base!=0xe000))return 0;
    out->foreground_base=base;out->hud_first=0x680;out->hud_last=0x700;
    out->camera_x=(int16_t)rw(ram,0x9932)/8;
    out->camera_y=(int16_t)rw(ram,0x9934)/8;
    out->scene_left=(int16_t)rw(ram,0x99d4)/8;
    out->scene_right=(int16_t)rw(ram,0x99d8)/8+320;
    if(out->scene_left<0)out->scene_left=0;
    if(out->scene_right>2048)out->scene_right=2048;
    if(out->scene_right-out->scene_left<(int)PC_WIDE_W)return 0;
    int origin=out->camera_x-(int)PC_WIDE_MARGIN;
    int end=(int16_t)rw(ram,0x99d8)/8+320-(int)PC_WIDE_W;
    if(end<0)end=0;
    if(origin>end)origin=end;
    if(origin<0)origin=0;
    out->sprite_shift=out->camera_x-origin;
    /* A transient camera target is not a map bound. Never apply an extreme
       projection while a scripted pan changes those targets. */
    if(out->sprite_shift<0 || out->sprite_shift>106)out->sprite_shift=PC_WIDE_MARGIN;
    for(unsigned i=0;i<64*64;i++){
        out->foreground[i]=(uint16_t)rw(ram,i*2);
        out->background[i]=(uint16_t)rw(ram,0x2000+i*2);
    }
    for(unsigned i=0;i<256*64;i++)out->world[i]=(uint16_t)rw(workspace,i*2);
    return 1;
}
