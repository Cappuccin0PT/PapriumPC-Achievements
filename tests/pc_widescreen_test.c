/* SPDX-License-Identifier: GPL-3.0-or-later
 * Synthetic maps/sprites only. No ROM, save or game-derived asset is used. */
#include "pc_wide.h"
#include "pr_local.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static PcFrame frame,before;
static PcPicture normal,wide;
static PrWideMap map;
static uint8_t ram[65536],ram_before[65536],workspace[32768];
static void b(unsigned a,unsigned v){ram[a^1u]=(uint8_t)v;}
static void word(unsigned a,unsigned v){b(a,v>>8);b(a+1,v);}
static void sat(unsigned i,unsigned x,unsigned y,unsigned tile,unsigned next){
 unsigned a=0xf000+i*8;uint8_t *e=frame.start.vram+a;
 e[0]=(uint8_t)((y+128)>>8);e[1]=(uint8_t)(y+128);e[2]=0;e[3]=(uint8_t)next;
 e[4]=(uint8_t)((tile|0x8000)>>8);e[5]=(uint8_t)tile;e[6]=(uint8_t)((x+128)>>8);e[7]=(uint8_t)(x+128);
 memcpy(frame.start.sat_cache[i],e,4);
}
int main(void)
{
 PrOptions opt={0};
 assert(!pc_wide_prepare(&map,ram,workspace,sizeof(workspace)));
 b(0x98dc,6);word(0x997c,0xc000);word(0x99d8,2048);
 assert(!pc_wide_prepare(&map,ram,NULL,0));
 for(unsigned i=0;i<4096;i++)word(i*2,1);
 for(unsigned i=0;i<16384;i++){workspace[i*2]=1;workspace[i*2+1]=0;}
 /* Poison cached columns outside the original viewport: complete source wins. */
 for(unsigned x=40;x<64;x++)for(unsigned y=0;y<64;y++)word((x*64+y)*2,2);
 memcpy(ram_before,ram,sizeof(ram));assert(pc_wide_prepare(&map,ram,workspace,sizeof(workspace)));
 assert(!memcmp(ram,ram_before,sizeof(ram)));assert(map.sprite_shift==0);
 frame.start.regs[0]=4;frame.start.regs[1]=0x40;frame.start.regs[12]=1;
 frame.start.regs[2]=0x30;frame.start.regs[4]=7;frame.start.regs[16]=1;
 frame.start.regs[5]=0x78;frame.start.regs[13]=0x3d;
 frame.start.cram[1]=0x00e;frame.start.cram[2]=0x0e0;frame.start.cram[3]=0xe00;
 memset(frame.start.vram+32,0x11,32);memset(frame.start.vram+64,0x33,32);
 memset(frame.start.vram+0x680*32,0x22,32);
 for(unsigned a=0xc000;a<0xd000;a+=2){frame.start.vram[a]=0;frame.start.vram[a+1]=1;}
 memset(frame.start.vram+10*32,0x33,4*32);
 sat(0,16,5,0x680,1);sat(1,100,100,2,2);sat(2,318,100,2,3);
 sat(3,383,150,10,4);frame.start.vram[0xf000+3*8+2]=12;frame.start.sat_cache[3][2]=12;
 sat(4,(unsigned)-128,160,10,0);frame.start.vram[0xf000+4*8+2]=12;frame.start.sat_cache[4][2]=12;
 before=frame;pr_render(&frame,&opt,&normal);assert(!normal.wide_background);
 opt.wide_background=1;pr_render(&frame,&opt,&wide);assert(!wide.wide_background);
 opt.wide_map=&map;pr_render(&frame,&opt,&wide);assert(wide.wide_background);
 assert(!memcmp(&frame,&before,sizeof(frame)));assert(!memcmp(wide.rgb,normal.rgb,sizeof(normal.rgb)));
 assert(wide.wide_rgb[100][400]==0xff0000); /* no stale blue source-ring column */
 assert(wide.wide_rgb[5][16+53]==normal.rgb[5][16]); /* centered HUD */
 assert(wide.wide_rgb[5][16+53]==0x00ff00);
 assert(wide.wide_rgb[100][100]==normal.rgb[100][100]); /* world at left-edge camera */
 assert(wide.wide_rgb[100][100]==0x0000ff);
 assert(wide.wide_rgb[100][324]==0x0000ff); /* continue the offscreen sprite */
 assert(wide.wide_rgb[100][153]==0xff0000); /* world sprites are not HUD */
 opt.limits=PR_LIMITS_NONE;pr_render(&frame,&opt,&wide);assert(wide.wide_rgb[100][100]==0x0000ff);
 map.camera_x=106;map.scene_right=426;
 frame.start.vram[0xf400]=3;frame.start.vram[0xf401]=150; /* H scroll 918 */
 pr_render(&frame,&opt,&wide);assert(wide.wide_background);
 for(unsigned x=0;x<16;x++){assert(wide.wide_rgb[150][x]==0xff0000);assert(wide.wide_rgb[160][x]==0xff0000);}
 map.camera_x=0;map.scene_right=576;frame.start.vram[0xf400]=frame.start.vram[0xf401]=0;
 /* Reframing never samples the poisoned background beyond the old viewport. */
 for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++)map.background[y*64+x]=x<40?1:2;
 for(unsigned x=0;x<40;x++)map.background[x]=2; /* cropped top border */
 frame.start.regs[11]=3; /* line-scrolled planes still need reframing */
 assert((pr_plane_world(&frame.start,&map,0,425,1,0)&15u)==1);
 frame.start.regs[11]=0;
 /* A live animated background wins over stale source data. */
 frame.start.vram[0xe001]=2;
 assert((pr_plane_world(&frame.start,&map,0,53,1,53)&15u)==3);
 frame.start.vram[0xe07f]=1;
 assert((pr_plane_world(&frame.start,&map,0,52,1,53)&15u)==1);
 frame.start.vram[0xe07f]=0;
 frame.start.vram[0xe001]=0;
 /* Half-ring ambiguity must not map the left extension to negative X. */
 map.camera_x=64;frame.start.vram[0xf400]=0xfe;frame.start.vram[0xf401]=0xc0;
 assert((pr_plane_world(&frame.start,&map,100,0,0,53)&15u)==1);
 map.camera_x=0;frame.start.vram[0xf400]=frame.start.vram[0xf401]=0;
 map.foreground[20*64+12]=2; /* a RAM edit not yet transferred to the VDP */
 assert((pr_plane_world(&frame.start,&map,100,160,0,0)&15u)==1);
 /* At a sub-tile camera offset the live tile must continue across both seams. */
 frame.start.vram[0xf400]=3;frame.start.vram[0xf401]=255;
 map.camera_x=1;
 map.world[40*64+12]=2;
 assert((pr_plane_world(&frame.start,&map,100,320,0,0)&15u)==1);
 assert((pr_plane_world(&frame.start,&map,100,327,0,0)&15u)==1);
 map.world[40*64+12]=1;
 map.camera_x=9;frame.start.vram[0xf401]=247;
 map.world[64+12]=2;
 assert((pr_plane_world(&frame.start,&map,100,8,0,9)&15u)==1);
 map.world[64+12]=1;
 map.camera_x=0;frame.start.vram[0xf400]=frame.start.vram[0xf401]=0;
 /* Output line zero samples backdrop line 27, including its row scroll. */
 frame.start.regs[11]=3;frame.start.vram[0xf403]=8;
 assert((pr_plane_world(&frame.start,&map,0,0,1,0)&15u)==1);
 frame.start.vram[0xf403]=0;frame.start.regs[11]=0;
 /* The panorama only has a 64 by 64 backdrop. */
 frame.start.regs[16]=3;pr_render(&frame,&opt,&wide);assert(!wide.wide_background);
 frame.start.regs[16]=0x31;pr_render(&frame,&opt,&wide);assert(!wide.wide_background);
 frame.start.regs[16]=1;
 /* Intercom-style empty border: crop 32 pixels, keep interior openings. */
 int edge;
 map.camera_x=64;
 for(int i=0;i<4*64;i++)map.world[i]=0x4000;
 assert(pr_world_layout(&frame.start,&map,&edge)&&edge==32);
 for(int i=4*64;i<12*64;i++)map.world[i]=0x4000;
 map.camera_x=132;
 assert(pr_world_layout(&frame.start,&map,&edge)&&edge==36);
 map.camera_x=64;
 for(int i=4*64;i<12*64;i++)map.world[i]=1;
 map.world[0]=1;
 assert(pr_world_layout(&frame.start,&map,&edge)&&edge==53);
 for(int i=0;i<4*64;i++)map.world[i]=1;
 map.camera_x=192;
 for(int i=68*64;i<72*64;i++)map.world[i]=0x4000;
 assert(pr_world_layout(&frame.start,&map,&edge)&&edge==74);
 for(int i=68*64;i<72*64;i++)map.world[i]=1;
 map.camera_x=0;
 /* A room illustrated for 320px must fall back, not reveal its black mask. */
 memset(frame.start.vram+96,0x44,32);
 for(unsigned x=40;x<256;x++)for(unsigned y=0;y<64;y++)map.world[x*64+y]=3;
 pr_render(&frame,&opt,&wide);assert(!wide.wide_background);
 for(unsigned i=0;i<16384;i++)map.world[i]=1;
 map.camera_x=80;
 for(unsigned x=0;x<9;x++)for(unsigned y=0;y<64;y++)map.world[x*64+y]=3;
 int projection;assert(pr_world_layout(&frame.start,&map,&projection)&&projection==8);
 map.camera_x=0;for(unsigned i=0;i<16384;i++)map.world[i]=1;
 frame.start.regs[12]=0;pr_render(&frame,&opt,&wide);assert(!wide.wide_background);
 frame.start.regs[12]=1;frame.start.regs[11]=4;pr_render(&frame,&opt,&wide);assert(!wide.wide_background);
 frame.start.regs[11]=0;frame.start.regs[18]=4;pr_render(&frame,&opt,&wide);assert(!wide.wide_background);
 word(0x9932,640);word(0x9934,2304);word(0x99d8,1984);
 assert(pc_wide_prepare(&map,ram,workspace,sizeof(workspace)));assert(map.camera_y==288&&map.sprite_shift==53);
 puts("PASS: complete maps replace stale columns; aligned world sprites and centered HUD; original output/input intact; safe unsupported-mode fallback");
}
