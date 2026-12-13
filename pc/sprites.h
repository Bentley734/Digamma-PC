/* Small hand-drawn menu sprites. Each cell spans 4 native pixels.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once

static const char *const devices[SYSTEMS][17] = {
    [DIGAMMA_SECTION_GB] = {
        " ########### ", "#wwwwwwwwwws#", "#sssssssssss#", "#wddddddddss#",
        "#wdMgggggdss#", "#wdggggggdss#", "#wdggggggdss#", "#wdddddddsss#",
        "#wwwwwwwwwws#", "#ww#wwwwwRRs#", "#w###wwRRwws#", "#ww#wwwwwwws#",
        "#wwwwddwdwss#", "#wwwwwwwsws# ", "#sssssssss#  ", " #########   "
    },
    [DIGAMMA_SECTION_GBC] = {
        "  #########  ", " #TTTTTTTTT# ", "#Ttdddddddtb#", "#Tddhhhhddtb#",
        "#Tddhcccddtb#", "#Tddccccddtb#", "#Tddddddddtb#", "#Ttddddddttb#",
        "#Ttttttttttb#", "#Tt#ttttt##b#", "#T###tt##ttb#", "#Tt#tttttttb#",
        "#Tttt#t#tttb#", "#Tttttttttbb#", " #bbbbbbbbb# ", "  #########  "
    },
    [DIGAMMA_SECTION_GBA] = {
        "   ##############   ", " ##llllllllllllll## ", "#lpppddddddddddpppv#",
        "#lp#pdHhhhhhhhdpppv#", "#l###dhhccccccdp##v#", "#lp#pdhcccccccd#ppv#",
        "#lpppdccccccccdpppv#", "#lpspddddddddddpppv#", " #ppppppsspppppppv# ",
        "  ##vvvvvvvvvvvv##  ", "    ############    "
    },
    [DIGAMMA_SECTION_NES] = {
        " ################## ", "#wwwwwwwwwwwwwwwwws#", "#wddddddSSSSdddddds#",
        "#wdd#dddSSSSdddddds#", "#wd###dddddddRRdRRs#", "#wdd#dddsdsddRRdRRs#",
        "#wddddddSSSSdddddds#", "#wdddddddddddddddds#", "#ssssssssssssssssss#",
        " ################## "
    },
    [DIGAMMA_SECTION_SNES] = {
        "  ################  ", " #wwwwwwwwwwwwwwww# ", "#wwssswwwwwwwwsssws#",
        "#wsd#dswwwwwwssYsss#", "#ws###swwdwdwsGssRs#", "#wsd#dswdwdwwssBsss#",
        "#wwssswwwwwwwwsssws#", "#swwwws######swwwss#", " #ssss#      #ssss# ",
        "  ####        ####  "
    },
    [DIGAMMA_SECTION_GENESIS] = {
        "    ############    ", "  ##SSSSSSSSSSSS##  ", " #Sddddddddddddddd# ",
        "#Sdd#ddddssdddddRRd#", "#Sd###dddddddRRdRRd#", "#Sdd#dddddRRdRRdddd#",
        "#SddddddddRRddddddd#", "#dddddd######dddddd#", "#dddd##      ##dddd#",
        " #dd#          #dd# ", "  ##            ##  "
    }
};

static void device(int x, int y, int section)
{
    static const COLORREF colors[128] = {
        ['#'] = RGB(11,12,28), ['w'] = RGB(244,240,250), ['s'] = RGB(178,175,199),
        ['S'] = RGB(108,106,139), ['d'] = RGB(56,53,78), ['M'] = RGB(239,255,186),
        ['g'] = RGB(170,201,103), ['T'] = RGB(137,255,253), ['t'] = RGB(29,214,204),
        ['b'] = RGB(33,139,171), ['H'] = RGB(241,251,255), ['h'] = RGB(184,228,254),
        ['c'] = RGB(93,152,230), ['l'] = RGB(208,181,255), ['p'] = RGB(149,109,246),
        ['v'] = RGB(99,66,194), ['R'] = RGB(247,65,101), ['B'] = RGB(44,92,230),
        ['G'] = RGB(32,172,113), ['Y'] = RGB(255,207,15),
    };
    const char *const *rows = devices[section];
    int h = 0;
    while (rows[h]) ++h;
    int left = x - (int)strlen(rows[0]);
    for (int i = 0; i < h; ++i) {
        const char *s = rows[i];
        for (int j = 0; s[j]; ) {
            int first = j;
            char c = s[j++];
            while (s[j] == c) ++j;
            if (c != ' ') box(left+first*2, y-h+i*2, 2*(j-first), 2, 0, colors[(unsigned char)c]);
        }
    }
}

enum symbol { CART, GEAR, RESUME, PAUSE, PALETTE, SCALE, SCREEN, PAD, SPEAKER, CHIP, MUTED, STYLE };
static void glyph(int x, int y, enum symbol id, COLORREF color)
{
    /* 12 x 12 monochrome bitmaps, centered on (x,y). */
    static const uint16_t shapes[][12] = {
        [CART]    = {0x7fe,0xc03,0xcf3,0xcf3,0xcf3,0xcf3,0xc03,0xfff,0xfff,0xc03,0xd53,0x7fe},
        [GEAR]    = {0x0f0,0x6f6,0x7fe,0x3fc,0xf0f,0xf0f,0xf0f,0xf0f,0x3fc,0x7fe,0x6f6,0x0f0},
        [RESUME]  = {0x000,0x300,0x3c0,0x3f0,0x3fc,0x3ff,0x3ff,0x3fc,0x3f0,0x3c0,0x300,0x000},
        [PAUSE]   = {0,0x70e,0x70e,0x70e,0x70e,0x70e,0x70e,0x70e,0x70e,0x70e,0x70e,0},
        [PALETTE] = {0x0f0,0x3fc,0x66e,0x66e,0xff3,0xbff,0xbff,0xf0f,0x61e,0x700,0x3c0,0x0c0},
        [SCALE]   = {0xf0f,0xf0f,0xc03,0xc03,0x000,0x000,0x000,0x000,0xc03,0xc03,0xf0f,0xf0f},
        [SCREEN]  = {0x000,0x7fe,0xfff,0xc03,0xc03,0xc03,0xc03,0xfff,0x7fe,0x060,0x1f8,0x000},
        [PAD]     = {0,0,0x3fc,0x7fe,0x6ff,0x47d,0x6f7,0xfff,0xf0f,0x606,0,0},
        [SPEAKER] = {0,0x024,0x062,0x0e9,0xfe5,0xfe5,0xfe5,0xfe5,0x0e9,0x062,0x024,0},
        [CHIP]    = {0x150,0x150,0x3fc,0xf0f,0x36c,0xf6f,0x36c,0xf6f,0x30c,0x3fc,0x150,0x150},
        [MUTED]   = {0,0x020,0x060,0x0e0,0xfe9,0xfe6,0xfe6,0xfe9,0x0e0,0x060,0x020,0},
        [STYLE]   = {0x060,0x198,0x606,0x801,0x606,0x198,0x861,0x606,0x198,0x861,0x606,0x1f8}
    };
    for (int i = 0; i < 12; ++i)
        for (int j = 0; j < 12; ++j)
            if (shapes[id][i] & (0x800 >> j)) box(x-12+j*2, y-12+i*2, 2, 2, 0, color);
}
