/* SPDX-License-Identifier: GPL-3.0-or-later
 * Synthetic resident tiles only. Check unchanged center and untouched input. */
#include "pc_frame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static PcFrame frame,before;
static PcPicture normal,wide;
int main(void)
{
    PrOptions opt={0};
    frame.start.regs[0]=4;frame.start.regs[1]=0x40;frame.start.regs[12]=1;
    frame.start.regs[2]=0x30;frame.start.regs[4]=7;frame.start.regs[16]=1;
    frame.start.regs[13]=0x3c;frame.start.cram[1]=0x0e;
    memset(frame.start.vram+32,0x11,32);
    for(unsigned a=0xc000;a<0xd000;a+=2){frame.start.vram[a]=0;frame.start.vram[a+1]=1;}
    before=frame;pr_render(&frame,&opt,&normal);assert(!normal.wide_background);
    opt.wide_background=1;pr_render(&frame,&opt,&wide);assert(wide.wide_background);
    assert(!memcmp(&frame,&before,sizeof(frame)));
    assert(!memcmp(wide.rgb,normal.rgb,sizeof(normal.rgb)));
    for(unsigned y=0;y<224;y++){
        assert(!memcmp(wide.wide_rgb[y]+PC_WIDE_MARGIN,normal.rgb[y],320*sizeof(uint32_t)));
        assert(wide.wide_rgb[y][0]==normal.rgb[y][0]);
        assert(wide.wide_rgb[y][PC_WIDE_W-1]==normal.rgb[y][319]);
    }
    frame.start.regs[12]=0;pr_render(&frame,&opt,&wide);assert(!wide.wide_background);
    puts("PASS: experimental scenery sides, exact original center, no machine/frame mutation, 256px exclusion");
}
