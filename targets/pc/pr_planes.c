/* Copyright (C) 2026 Marsupial Solutions LLC
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Planes A and B and the window, one line at a time.
 *
 * The chip fetches a plane in 2-cell columns. H scroll moves the plane as a whole: its low four bits shift the pixels, the rest choose which columns of
 * the map are fetched. With a shift, one more column shows at the left edge, so a line fetches a column numbered -1 first. V scroll comes from one word per plane
 * or from one word per column, by register 11.
 */
#include "pr_local.h"

/* Plane sizes in cells, from register 16's two fields. The value the hardware manual forbids is taken as 64 here. */
static const uint16_t plane_cells[4] = { 32, 64, 64, 128 };

/* One cell's eight pixels into the buffer. entry is the map word: priority, palette, V flip, H flip, tile. */
static inline void draw_tile(uint8_t *dst, const uint8_t *vram, unsigned entry, unsigned pixel_row)
{
    const uint8_t *p = &vram[(entry & 0x7FFu) * 32u + ((entry & 0x1000u) ? 7u - pixel_row : pixel_row) * 4u];
    const uint8_t bits = (uint8_t)(((entry >> 15) << 6) | (((entry >> 13) & 3u) << 4));
    if (entry & 0x0800u) {
        dst[0] = (uint8_t)(bits | (p[3] & 15u));
        dst[1] = (uint8_t)(bits | (p[3] >> 4));
        dst[2] = (uint8_t)(bits | (p[2] & 15u));
        dst[3] = (uint8_t)(bits | (p[2] >> 4));
        dst[4] = (uint8_t)(bits | (p[1] & 15u));
        dst[5] = (uint8_t)(bits | (p[1] >> 4));
        dst[6] = (uint8_t)(bits | (p[0] & 15u));
        dst[7] = (uint8_t)(bits | (p[0] >> 4));
    } else {
        dst[0] = (uint8_t)(bits | (p[0] >> 4));
        dst[1] = (uint8_t)(bits | (p[0] & 15u));
        dst[2] = (uint8_t)(bits | (p[1] >> 4));
        dst[3] = (uint8_t)(bits | (p[1] & 15u));
        dst[4] = (uint8_t)(bits | (p[2] >> 4));
        dst[5] = (uint8_t)(bits | (p[2] & 15u));
        dst[6] = (uint8_t)(bits | (p[3] >> 4));
        dst[7] = (uint8_t)(bits | (p[3] & 15u));
    }
}

/* Side scenery uses the source maps before the console's smaller VRAM ring
   drops columns/rows outside its viewport. Keep world Y for the 64-row source
   ring; the hardware name table normally wraps after only 32 rows. */
static int guard_column(const PcVdpState *s,const PrWideMap *map,int column)
{
    unsigned top=(unsigned)map->camera_y>>3;
    unsigned entry=map->world[(unsigned)column*64+(top&63u)];
    for(unsigned y=1;y<29;y++)if(map->world[(unsigned)column*64+((top+y)&63u)]!=entry)return 0;
    const uint8_t *tile=s->vram+(entry&2047u)*32;
    unsigned nibble=tile[0]&15u;
    if(!nibble)return 0;
    for(unsigned i=0;i<32;i++)if(tile[i]!=(nibble*17u))return 0;
    /* Uniform opaque black padding is outside the illustrated room. A sky or
       transparent foreground column is not an art boundary. */
    return s->cram[((entry>>13)&3u)*16+nibble]==0;
}
/* Some rooms start with empty foreground columns. Only trim a continuous
   border of blank tile zero, never an isolated opening inside the room. */
static int empty_edge(const PrWideMap *map,int col)
{
    unsigned top=(unsigned)map->camera_y>>3;
    for(unsigned row=0;row<29;row++)
        if(map->world[col*64+((top+row)&63u)]&2047u)return 0;
    return 1;
}
int pr_world_layout(const PcVdpState *s,const PrWideMap *map,int *shift)
{
    int left=map->scene_left,right=map->scene_right,first=map->camera_x/8,last=(map->camera_x+319)/8;
    if(left<0 || right>2048 || map->camera_x<left || map->camera_x+320>right)return 0;
    unsigned i=0;
    while(i<32 && !s->vram[i])i++;
    if(i==32){
        int lo=left/8,hi=(right+7)/8;
        {
            int col=lo;
            while(col<first && empty_edge(map,col))col++;
            if(col-lo>=2 && !empty_edge(map,col))left=col*8;
        }
        {
            int col=hi;
            while(col>last+1 && empty_edge(map,col-1))col--;
            if(hi-col>=2 && !empty_edge(map,col-1))right=col*8;
        }
    }
    for(int col=first-1;col>=left/8;col--)if(guard_column(s,map,col)){left=(col+1)*8;break;}
    for(int col=last+1;col<(right+7)/8;col++)if(guard_column(s,map,col)){right=col*8;break;}
    if(right-left<(int)PC_WIDE_W)return 0;
    int origin=map->camera_x-(int)PC_WIDE_MARGIN;
    if(origin<left)origin=left;
    if(origin>right-(int)PC_WIDE_W)origin=right-(int)PC_WIDE_W;
    *shift=map->camera_x-origin;
    return *shift>=0 && *shift<=106;
}
uint8_t pr_plane_world(const PcVdpState *s,const PrWideMap *map,int line,int x,int plane,int shift)
{
    unsigned base=plane?((s->regs[4]&7u)<<13):((s->regs[2]&0x38u)<<10);
    int foreground=base==map->foreground_base;
    /* A full-width, uniformly scrolling hardware plane already contains
       enough pixels for the panorama. Keep its live animation and scale.
       Wrap continuously like the original, including when the view
       straddles the last and first columns during a camera pan. */
    if(!foreground && (s->regs[16]&3u)==1 && !(s->regs[11]&7u)){
        unsigned px=((unsigned)(x-shift)-pr_h_scroll(s,line,plane))&511u;
        unsigned py=(unsigned)line+s->vsram[plane];
        unsigned rows=plane_cells[(s->regs[16]>>4)&3u];
        unsigned addr=base+(((py>>3)&(rows-1))*64+(px>>3))*2;
        uint8_t pixels[8];
        draw_tile(pixels,s->vram,pr_word(s->vram,addr),py&7u);
        return pixels[px&7u];
    }
    /* A line-scrolled backdrop must sample its scroll and tile on the same
       source row, including when the upper and lower borders are cropped. */
    int source_line=foreground?line:(line*320+112*((int)PC_WIDE_W-320))/(int)PC_WIDE_W;
    int scroll=(int)pr_h_scroll(s,source_line,plane);
    int source;
    if(foreground) source=x-shift-scroll;
    else {
        /* Fit the ORIGINAL valid distant backdrop across the panorama, using
           the same scale on both axes. The vertical excess is cropped, not
           stretched. Never sample uninitialized background columns. Foreground
           geometry and world sprites use their original pixel scale. */
        source=x*320/(int)PC_WIDE_W-scroll;
    }
    unsigned sx=(unsigned)source;
    unsigned sy=(unsigned)source_line+s->vsram[plane];
    unsigned w=plane_cells[s->regs[16]&3u],h=plane_cells[(s->regs[16]>>4)&3u];
    if(foreground) {
        /* H/V scroll keep only the hardware ring's coordinate bits. Restore
           the source Y half from the actual camera, including vertical rooms. */
        int vy=(int)(s->vsram[plane]&255u);
        int camera=map->camera_y;
        int delta=(vy-(camera&255)+128)&255;delta-=128;
        sy=(unsigned)(line+camera+delta);
    }
    unsigned cx=(sx>>3)&(w-1u),cy=(sy>>3)&(foreground?63u:(h-1u));
    unsigned entry;
    if(foreground) {
        int game_x=x-shift;
        int vx=(-scroll)&511;
        int camera_delta=(vx-(map->camera_x&511)+256)&511;camera_delta-=256;
        /* Deep Storage can place the hardware view half a ring away from
           the camera. Pick the valid copy before adding the side margin. */
        int origin=map->camera_x+camera_delta;
        if(origin<0)origin+=512;
        if(origin>2048-320)origin-=512;
        int world_x=origin+game_x;
        /* Visible cells can include dynamic doors or other live map edits.
           Only the original viewport's source cache is known to be current;
           beyond it use the complete cartridge map, not stale ring columns. */
        /* Use one entry for the whole tile, even when only one pixel of
           a moving door or animated edge is in the hardware viewport. */
        int tile_start=game_x-(int)(sx&7u);
        if(tile_start<320 && tile_start+8>0) {
            unsigned hardware_y=(unsigned)line+s->vsram[plane];
            entry=pr_word(s->vram,base+(((hardware_y>>3)&(h-1u))*w+cx)*2u);
        }
        else if(world_x>=0 && world_x<2048)entry=map->world[((unsigned)world_x>>3)*64u+cy];
        else entry=0;
    } else {
        if(cx>=64 || cy>=64)return 0;
        entry=map->background[cy*64u+cx];
    }
    uint8_t pixels[8];draw_tile(pixels,s->vram,entry,sy&7u);
    return pixels[sx&7u];
}

unsigned pr_h_scroll(const PcVdpState *s, int line, int plane)
{
    /* By register 11: one word for the whole plane; the first eight lines' words repeating; a word per cell; a word per line */
    static const uint8_t line_mask[4] = { 0x00, 0x07, 0xF8, 0xFF };
    unsigned table = (unsigned)(s->regs[13] & 0x3Fu) << 10;
    unsigned mode = PR_PLANT(11) ? (s->regs[11] & 3u) & 2u : s->regs[11] & 3u;
    unsigned index = (unsigned)line & line_mask[mode];
    return pr_word(s->vram, table + index * 4u + (PR_PLANT(12) ? 2u : (unsigned)plane * 2u)) & 0x3FFu;
}

void pr_scroll_columns(const PcVdpState *s, int plane, uint16_t *scroll_columns)
{
    int column;
    if (s->regs[11] & 4u) {
        /* A scroll word per 2-cell column. The column hidden at the left edge has no word of its own: for both planes it takes two words of the memory anded together, the last
           two in the 320 pixel mode, and in the 256 pixel mode the two the exact chip model shows */
        scroll_columns[0] = PR_PLANT(29) ? s->vsram[plane] : (s->regs[12] & 1u) ? (uint16_t)(s->vsram[38] & s->vsram[39]) : (uint16_t)(s->vsram[35] & s->vsram[36]);
        for (column = 1; column < PR_COLUMNS; column++) {
            int word = column - 1;
            if (PR_PLANT(13))
                word = column;
            scroll_columns[column] = s->vsram[(unsigned)(word * 2 + plane) % PC_VSRAM_WORDS];
        }
    } else {
        for (column = 0; column < PR_COLUMNS; column++)
            scroll_columns[column] = s->vsram[plane];
    }
}

/* Draws the scrolled plane's columns, first to last. skip, when given, marks columns the window takes. */
static void draw_scrolled(const PcVdpState *s, int line, unsigned base, unsigned scroll, const uint16_t *scroll_columns, uint8_t *buffer, int columns,
                          const uint8_t *skip)
{
    const unsigned width = plane_cells[s->regs[16] & 3u], height = plane_cells[(s->regs[16] >> 4) & 3u];
    const unsigned fine = scroll & 15u;
    unsigned source = (0u - (scroll >> 4)) * 2u - 2u;       /* the map column of the hidden column's left cell */
    int column;

    for (column = 0; column < columns; column++, source += 2u) {
        unsigned y, row_base;
        uint8_t *dst;
        if (skip && skip[column])
            continue;
        y = (unsigned)line + scroll_columns[column];
        row_base = base + ((y >> 3) & (height - 1u)) * width * 2u;
        dst = buffer + (PR_MARGIN - 16 + column * 16 + (int)fine);
        draw_tile(dst, s->vram, pr_word(s->vram, row_base + (source & (width - 1u)) * 2u), y & 7u);
        draw_tile(dst + 8, s->vram, pr_word(s->vram, row_base + ((source + 1u) & (width - 1u)) * 2u), y & 7u);
    }
}

void pr_plane_b_line(const PcVdpState *s, int line, unsigned scroll, const uint16_t *scroll_columns, uint8_t *buffer)
{
    const int columns = (s->regs[12] & 1u) ? PR_COLUMNS : PR_COLUMNS_H32;
    draw_scrolled(s, line, (unsigned)(s->regs[4] & 7u) << 13, scroll, scroll_columns, buffer, columns, NULL);
}

/* Plane A, with the window in the columns or lines that show it. The window does not scroll and takes the place of plane A in its columns. */
void pr_plane_a_line(const PcVdpState *s, int line, unsigned scroll, const uint16_t *scroll_columns, uint8_t *buffer)
{
    const unsigned h40 = s->regs[12] & 1u;
    const int columns = h40 ? PR_COLUMNS : PR_COLUMNS_H32;
    const unsigned base = (unsigned)(s->regs[2] & 0x38u) << 10;
    const unsigned win_h = s->regs[17], win_v = s->regs[18];
    const unsigned cell_line = (unsigned)line >> 3;
    const unsigned at_v = win_v & 0x1Fu, at_h = win_h & 0x1Fu;
    uint8_t in_window[PR_COLUMNS];
    int any = 0, column;
    int whole_line = (win_v & 0x80u) ? cell_line >= at_v : cell_line < at_v;

    if (PR_PLANT(14))
        whole_line = (win_v & 0x80u) ? cell_line > at_v : cell_line <= at_v;
    if (!whole_line && at_h == 0 && !(win_h & 0x80u)) {
        /* The common case: no window on this line */
        draw_scrolled(s, line, base, scroll, scroll_columns, buffer, columns, NULL);
        return;
    }
    for (column = 0; column < columns; column++) {
        int screen = column - 1;
        int inside = whole_line || ((win_h & 0x80u) ? screen >= (int)at_h : screen < (int)at_h);
        if (PR_PLANT(15) && !whole_line)
            inside = (win_h & 0x80u) ? screen > (int)at_h : screen <= (int)at_h;
        in_window[column] = (uint8_t)inside;
        any |= inside;
    }
    draw_scrolled(s, line, base, scroll, scroll_columns, buffer, columns, in_window);
    if (any) {
        const unsigned table = (unsigned)(s->regs[3] & (h40 ? 0x3Cu : 0x3Eu)) << 10;
        const unsigned row_base = table + cell_line * (h40 ? 64u : 32u) * 2u;
        for (column = 1; column < columns; column++) {
            if (in_window[column]) {
                unsigned cell = (unsigned)(column - 1) * 2u;
                uint8_t *dst = buffer + PR_MARGIN + cell * 8u;
                draw_tile(dst, s->vram, pr_word(s->vram, row_base + cell * 2u), (unsigned)line & 7u);
                draw_tile(dst + 8, s->vram, pr_word(s->vram, row_base + (cell + 1u) * 2u), (unsigned)line & 7u);
            }
        }
        /* Where a window on the left ends, plane A's first column comes later than its place by the fine scroll, and the gap this leaves shows the end of that same column */
        if (!whole_line && !(win_h & 0x80u)) {
            const unsigned fine = scroll & 15u, edge = PR_MARGIN + at_h * 16u;
            unsigned i;
            for (i = 0; i < fine; i++)
                buffer[edge + i] = PR_PLANT(30) ? 0 : buffer[edge + 16u + i];
        }
    }
}
