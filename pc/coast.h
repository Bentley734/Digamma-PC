/* Native-resolution tropical menu backgrounds. SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "palms.h"

static int is_coast(enum menu_style s) { return s == GOLDEN_HOUR || s == VICE_PINK; }

/* Keep one background in memory. Changing the selection within a menu only
 * requires copying this buffer before drawing the controls. */
static uint32_t *coast;
static enum menu_style coast_style;

static void destroy_coast(void)
{
    free(coast);
    coast = NULL;
}

static void paint_coast(int pink)
{
    /* Top to bottom, in RGB order. The warm glow behind the crown sits
     * off-center so long shelf titles have a quiet area on the left. */
    static const uint32_t skies[2][5] = {
        {0x495db4,0x9f70b7,0xed819e,0xffb567,0xffd793},
        {0xaf3095,0xce3e9c,0xe34b99,0xf4548b,0xff7497}
    };
    const uint32_t *sky = skies[pink];
    for (int y = 0; y < PC_HEIGHT; ++y) {
        int step = y/(PC_HEIGHT/4);
        uint32_t base = mix(sky[step],sky[step+1],y%(PC_HEIGHT/4),PC_HEIGHT/4);
        float dy = (y-306)/339.0f;
        for (int x = 0; x < PC_WIDTH; ++x) {
            float dx = (x-619)/443.0f;
            float glow = unit(1-dx*dx-dy*dy);
            uint32_t c = tint(base,pink ? 0xff8bb0 : 0xffad87,glow*glow*.84f);
            uint32_t *pixel = coast + y*PC_WIDTH+x;
            *pixel = tint(c,pink ? 0xffedcb : 0xffe3ab,glow*glow*glow*glow*.48f);
        }
    }
    uint32_t near_ink = pink ? 0x8e206f : 0x492859;
    uint32_t far_ink = pink ? 0xc03789 : 0x89517b;
    palm_tree(coast,266,135,675,125,51,far_ink,14);
    palm_tree(coast,314,98,690,96,70,far_ink,27);
    palm_tree(coast,377,48,751,82,120,near_ink,47);
    palm_tree(coast,34,584,220,-29,93,far_ink,34);
    palm_tree(coast,99,644,175,-26,53,near_ink,71);
    palm_tree(coast,418,627,211,26,79,near_ink,8);
    for (int y = 0; y < 342; ++y) {
        float strength = unit((341-y)/80.f);
        for (int x = 0; x < 650; ++x) {
            uint32_t *pixel = coast + y*PC_WIDTH+x;
            *pixel = tint(*pixel,pink ? 0x680d60 : 0x292451,
                          strength*unit((650-x)/225.f)*.53f);
        }
    }
}

static void coast_background(void)
{
    if (!coast || coast_style != style) {
        if (!coast) coast = malloc(PC_HEIGHT*PC_WIDTH*sizeof *coast);
        if (coast) {
            coast_style = style;
            paint_coast(style == VICE_PINK);
        }
    }
    if (coast) memcpy(pixels,coast,PC_HEIGHT*PC_WIDTH*sizeof *coast);
    else surface(0,0,432,768,0,0,INK(0x51255b),INK(0xe87887));
}

static void coast_panel(int x, int y, int w, int h, int r, int selected)
{
    int pink = style == VICE_PINK;
    COLORREF top = selected ? (pink ? INK(0xfff3ec) : INK(0x52296c)) : look->panel;
    COLORREF bottom = selected ? (pink ? INK(0xffc4d7) : INK(0x862c63)) :
                                (pink ? INK(0x350e43) : INK(0xffe6db));
    blend_surface(x,y+2,w,h,r,r,INK(0x381134),INK(0x381134),45);
    blend_surface(x,y,w,h,r,r,top,bottom,selected ? 256 : 245);
}
