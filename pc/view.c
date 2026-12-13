/* Native-resolution Windows phone UI. SPDX-License-Identifier: GPL-3.0-or-later */
#include "ui.h"
#include "retro.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "sunset.h"

extern IMAGE_DOS_HEADER __ImageBase;
static HDC dc;
static HBITMAP bitmap, old_bitmap;
static uint8_t *pixels;
static const uint8_t *skins[2];
enum { TITLE, COMPACT, BODY, SMALL, MONO, BRAND, NUMBER, FONTS };
static HFONT fonts[FONTS];
static const COLORREF bg = RGB(14,16,27), panel = RGB(31,35,52),
                      edge = RGB(50,55,78), quiet = RGB(125,134,162), white = RGB(246,247,250),
                      dim = RGB(188,195,218), lime = RGB(200,252,107), amber = RGB(255,193,111);
static const char *systems[] = {"Game Boy", "Game Boy Color", "Game Boy Advance",
                               "NES", "Super Nintendo", "Sega Genesis"};
static const char *builtins[] = {"binjgb", "binjgb", "mGBA", "FCEUmm", "LakeSnes", "ClownMDEmu"};

void view_destroy(void)
{
    if (old_bitmap) SelectObject(dc, old_bitmap);
    if (bitmap) DeleteObject(bitmap);
    if (dc) DeleteDC(dc);
    for (int i = 0; i < FONTS; ++i) {
        if (fonts[i]) DeleteObject(fonts[i]);
        fonts[i] = NULL;
    }
    dc = NULL;
    old_bitmap = bitmap = NULL;
    pixels = NULL;
}

int view_init(void)
{
    HMODULE module = (HMODULE)&__ImageBase;
    for (int i = 0; i < 2; ++i) {
        HRSRC resource = FindResourceA(module, MAKEINTRESOURCEA(10+i), RT_RCDATA);
        if (!resource || SizeofResource(module, resource) != PC_WIDTH * PC_HEIGHT * 4) return 0;
        skins[i] = LockResource(LoadResource(module, resource));
        if (!skins[i]) return 0;
    }
    BITMAPINFO info = {.bmiHeader = {
        .biSize = sizeof(BITMAPINFOHEADER), .biWidth = PC_WIDTH, .biHeight = -PC_HEIGHT,
        .biPlanes = 1, .biBitCount = 32, .biCompression = BI_RGB
    }};
    dc = CreateCompatibleDC(NULL);
    bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0);
    if (!dc || !bitmap) goto fail;
    old_bitmap = SelectObject(dc, bitmap);
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, GetStockObject(NULL_PEN));
    SelectObject(dc, GetStockObject(DC_BRUSH));
    make_sunset();
    static const int sizes[] = {41, 29, 21, 17, 15, 17, 19};
    for (int i = 0; i < FONTS; ++i) {
        fonts[i] = CreateFontW(-2 * sizes[i], 0, 0, 0, i == TITLE || i == COMPACT || i >= MONO ? FW_BOLD : FW_SEMIBOLD,
                               0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               ANTIALIASED_QUALITY, DEFAULT_PITCH, i >= MONO ? L"Consolas" : L"Segoe UI");
        if (!fonts[i]) goto fail;
    }
    return 1;
fail:
    view_destroy();
    return 0;
}

/* Layout uses half-size units. GDI rasterizes at the final 864 x 1536. */
static void box(int x, int y, int w, int h, int radius, COLORREF color)
{
    SetDCBrushColor(dc, color);
    if (radius) RoundRect(dc, 2*x, 2*y, 2*(x+w)+1, 2*(y+h)+1, 4*radius, 4*radius);
    else Rectangle(dc, 2*x, 2*y, 2*(x+w)+1, 2*(y+h)+1);
}

static void label(int x, int y, int width, int height, int font, COLORREF color,
                  const char *text, unsigned align)
{
    RECT rect = {x*2, y*2, (x+width)*2, (y+height)*2};
    SelectObject(dc, fonts[font]);
    SetTextColor(dc, color);
    DrawTextA(dc, text, -1, &rect, DT_NOPREFIX | align |
              (align & DT_WORDBREAK ? 0 : DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS));
}

#include "sprites.h"

static void chevron(int x, int y, int direction, COLORREF ink)
{
    for (int i = -3; i <= 3; i++)
        box(x + direction*(3-abs(i))*2, y+2*i-1, 3, 3, 0, ink);
}

/* A shallow lower edge keeps the selected row legible on the angled phone. */
static int tile(int i, int selected)
{
    int y = 151+63*i;
    box(20, y, 392, 55, 11, selected ? RGB(124,177,76) : edge);
    box(21, y+1, 390, selected ? 51 : 53, 10, selected ? lime : panel);
    return y+27;
}

static int measure(const char *text, int font)
{
    SIZE size;
    SelectObject(dc, fonts[font]);
    GetTextExtentPoint32A(dc, text, (int)strlen(text), &size);
    return (size.cx+1)/2;
}

static void cap(int x, int y, const char *key, const char *action)
{
    int w = max(29, measure(key, MONO)+15);
    box(x,y,w,26,5,RGB(77,83,108));
    box(x,y,w,24,5,RGB(43,48,68));
    label(x,y-1,w,26,MONO,white,key,DT_CENTER);
    label(x+w+9,y-2,184-w,29,SMALL,dim,action,DT_LEFT);
}

static void commands(const struct ui *u)
{
    int pad = u->pad, library = u->page == LIBRARY, home = u->page == HOME;
    box(23,668,386,1,0,edge);
    if (u->page == SETTINGS) {
        cap(25,682,pad ? "D-pad" : "Up / Down","Move");
        cap(219,682,pad ? "A" : "Enter","Change");
        cap(25,718,pad ? "Left / Right" : "< / >","Cycle");
        cap(219,718,pad ? "B" : "Backspace","Back");
        return;
    }
    int pages = library && u->counts[u->section] > ROWS;
    cap(25,682,pages ? "< / >" : pad ? "D-pad" : "Arrows",pages ? "Page" : "Move");
    cap(219,682,pad ? "A" : "Enter",library ? "Play" : "Open");
    cap(25,718,pad ? "Y" : "R","Refresh");
    cap(219,718,pad ? "B" : home ? "Esc" : "Backspace",home ? "Close" : "Back");
}

static void heading(const char *title, const char *sub)
{
    glyph(37,36,CART,lime);
    SetTextCharacterExtra(dc, 4);
    label(59,21,167,30,BRAND,lime,"DIGAMMA",DT_LEFT);
    SetTextCharacterExtra(dc, 0);
    int font = measure(title,TITLE) <= 242 ? TITLE : COMPACT;
    int width = measure(title,font)+3;
    label(26,51,width,56,font,bg,title,DT_LEFT);
    label(25,49,width,56,font,white,title,DT_LEFT);
    label(27,102,254,30,SMALL,dim,sub,DT_LEFT);
}

static void home_view(const struct ui *u)
{
    int total = 0;
    char text[80];
    for (int i = 0; i < SYSTEMS; i++) {
        int selected = u->cursor == i, y = tile(i,selected);
        int count = u->counts[i];
        total += count;
        device(55,y,i);
        label(89,y-19,232,38,BODY,selected ? bg : white,systems[i],DT_LEFT);
        snprintf(text,sizeof text,"%d",count);
        label(316,y-18,48,36,NUMBER,selected ? bg : count ? dim : quiet,text,DT_RIGHT);
        chevron(382,y,1,selected ? bg : quiet);
    }
    int selected = u->cursor == SYSTEMS;
    int y = tile(SYSTEMS,selected);
    glyph(55,y,GEAR,selected ? bg : dim);
    label(89,y-18,270,36,BODY,selected ? bg : white,"Settings",DT_LEFT);
    chevron(382,y,1,selected ? bg : quiet);
    if (u->loaded[0]) {
        selected = u->cursor == SYSTEMS+1;
        y = tile(SYSTEMS+1,selected);
        glyph(55,y,RESUME,selected ? bg : lime);
        label(89,y-25,280,28,BODY,selected ? bg : white,"Resume game",DT_LEFT);
        label(89,y+1,275,22,MONO,selected ? bg : dim,digamma_rom_basename(u->loaded),DT_LEFT);
        chevron(382,y,1,selected ? bg : lime);
    } else if (!total) {
        label(25,592,382,55,SMALL,dim,"Add games to roms, then refresh.",DT_CENTER);
    }
    snprintf(text,sizeof text,"%d cartridge%s",total,total == 1 ? "" : "s");
    heading("Library",text);
}

static void settings_view(const struct ui *u)
{
    static const char *names[] = {"Theme", "Scale", "Video", "Buttons", "Audio", "Cores"};
    static const char *values[OPTIONS][3] = {
        {"Pocket Black", "Atomic Purple", "Plain"}, {"Fit", "Integer"},
        {"Native", "30 FPS"}, {"Standard", "Swap A / B"},
        {"On", "Muted"}, {"Preferred", "Built-in"}
    };
    static const enum symbol icons[] = {PALETTE,SCALE,SCREEN,PAD,SPEAKER,CHIP};
    static const char *notes[OPTIONS][2] = {
        [SCALING] = {"Fit fills the available space and keeps the original proportions.",
                     "Integer scaling preserves an even grid of square pixels."},
        [VIDEO] = {"Show each frame at the cartridge's original speed.",
                   "Limit display updates to 30 FPS. The game still runs at its original speed."},
        [SWAP] = {"The two main buttons follow the controls shown in the help screen.",
                  "Swap the two main buttons on both keyboard and controller."},
        [MUTE] = {"Play through the default Windows audio device.",
                  "Silence the cartridge while keeping game audio available outside Digamma."},
        [BACKEND] = {"Use installed libretro cores, with built-in fallbacks. Switching closes the game and uses separate saves.",
                     "Use Digamma's original cores. Switching closes the game and uses separate saves."}
    };
    heading("Settings","Saved automatically");
    for (int i = 0; i < OPTIONS; ++i) {
        int active = u->cursor == i, y = tile(i,active);
        COLORREF ink = active ? bg : white;
        glyph(51,y,i == MUTE && u->prefs[MUTE] ? MUTED : icons[i],active ? bg : dim);
        label(79,y-20,111,40,BODY,ink,names[i],DT_LEFT);
        const char *value = values[i][u->prefs[i]];
        int w = measure(value,SMALL)+3;
        label(369-w,y-20,w,40,SMALL,active ? bg : dim,value,DT_RIGHT);
        chevron(382,y,1,active ? bg : quiet);
        if (active) chevron(356-w,y,-1,bg);
    }
    if (u->cursor == THEME) {
        int theme = u->prefs[THEME];
        label(25,539,360,25,MONO,dim,"THEME PREVIEW",DT_LEFT);
        for (int i = 0; i < 3; ++i) {
            int x = 23 + i*131;
            box(x,571,122,78,10,i == theme ? lime : edge);
            box(x+2,573,118,74,8,bg);
            if (i < 2) {
                BITMAPINFO info = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
                    .biWidth = PC_WIDTH, .biHeight = -PC_HEIGHT, .biPlanes = 1, .biBitCount = 32}};
                /* Sample the original controls for the swatches only. */
                SetStretchBltMode(dc,HALFTONE);
                SetBrushOrgEx(dc,0,0,NULL);
                StretchDIBits(dc,2*(x+5),2*576,224,136,0,PC_HEIGHT-1408,864,525,
                              skins[i],&info,DIB_RGB_COLORS,SRCCOPY);
            } else {
                glyph(x+61,601,SCREEN,dim);
                label(x+5,615,112,22,MONO,dim,"Plain",DT_CENTER);
            }
        }
    } else {
        label(27,548,365,28,MONO,lime,"ABOUT THIS SETTING",DT_LEFT);
        label(27,581,370,82,SMALL,dim,notes[u->cursor][u->prefs[u->cursor]],DT_WORDBREAK);
    }
}

static void shelf_view(const struct ui *u)
{
    int n = u->counts[u->section];
    char text[96];
    if (n) snprintf(text,sizeof text,"Cartridge %d of %d",u->cursor+1,n);
    else snprintf(text,sizeof text,"No cartridges");
    heading(systems[u->section],text);
    if (!n) {
        glyph(216,312,CART,lime);
        label(22,334,388,45,BODY,white,"This shelf is empty",DT_CENTER);
        snprintf(text,sizeof text,"Add games to roms/%s and refresh.",digamma_section_folder(u->section));
        label(20,380,392,36,SMALL,dim,text,DT_CENTER);
        return;
    }
    for (int i = u->first; i < n && i < u->first + ROWS; ++i) {
        int active = u->cursor == i, y = tile(i-u->first,active);
        int loaded = !strcmp(u->loaded,u->games[i]);
        glyph(49,y,loaded ? RESUME : CART,active ? bg : loaded ? lime : quiet);
        char title[DIGAMMA_ROM_NAME_MAX+1];
        snprintf(title,sizeof title,"%s",digamma_rom_basename(u->games[i]));
        char *suffix = strrchr(title,'.');
        if (suffix && suffix != title) *suffix = '\0';
        label(75,y-18,297,36,measure(title,BODY) > 297 ? SMALL : BODY,active ? bg : white,title,DT_LEFT);
        chevron(382,y,1,active ? bg : quiet);
    }
    const char *file = digamma_rom_basename(u->games[u->cursor]);
    label(25,599,382,59,MONO,dim,file,DT_WORDBREAK | DT_EDITCONTROL | DT_END_ELLIPSIS);
}

static void menu_view(const struct ui *u)
{
    paint_sunset(pixels);
    box(0,SKY_H*2,432,768-SKY_H*2,0,bg);
    if (u->page == HOME) home_view(u);
    else if (u->page == SETTINGS) settings_view(u);
    else shelf_view(u);
    commands(u);
}

static void play_view(const struct ui *u, struct digamma_video v)
{
    int theme = u->prefs[THEME];
    if (theme < 2) memcpy(pixels, skins[theme], PC_WIDTH*PC_HEIGHT*4);
    else memset(pixels, 0, PC_WIDTH*PC_HEIGHT*4);
    if (v.rgba && v.width && v.height && v.pitch >= 4*v.width) {
        int room = theme < 2 ? 778 : PC_HEIGHT;
        double scale = (double)PC_WIDTH/v.width;
        if (scale*v.height > room) scale = (double)room/v.height;
        if (u->prefs[SCALING] && scale >= 1) scale = (int)scale;
        int w = (int)(v.width*scale+0.5), h = (int)(v.height*scale+0.5);
        int x0 = (PC_WIDTH-w)/2, y0 = (room-h)/2;
        /* Nearest-neighbor gameplay. Never resample the controls or bezel. */
        unsigned source_x[PC_WIDTH];
        for (int x = 0; x < w; ++x) source_x[x] = 4 * ((2*x+1)*v.width / (2*w));
        for (int y = 0; y < h; ++y) {
            const uint8_t *src = v.rgba + ((2*y+1)*v.height / (2*h))*v.pitch;
            uint8_t *dst = pixels + ((y+y0)*PC_WIDTH+x0)*4;
            for (int x = 0; x < w; ++x, dst += 4) {
                const uint8_t *p = src + source_x[x];
                dst[0] = p[2]; dst[1] = p[1]; dst[2] = p[0]; dst[3] = 255;
            }
        }
    }
    if (!u->help) return;
    int section = digamma_rom_section(u->loaded);
    const char *name = u->retro ? pc_retro_name(section) : builtins[section];
    box(12,401,408,349,17,edge);
    box(13,402,406,347,16,bg);
    glyph(43,430,PAUSE,lime);
    label(65,413,206,34,MONO,lime,"PAUSED",DT_LEFT);
    label(207,413,190,34,MONO,dim,name,DT_RIGHT);
    label(32,445,369,37,BODY,white,digamma_rom_basename(u->loaded),DT_LEFT);
    box(32,489,365,1,0,edge);
    int pad = u->pad;
    cap(31,508,pad ? "A / B" : "Z / X",u->prefs[SWAP] ? "B / A" : "A / B");
    cap(221,508,pad ? "D-pad" : "Arrows","Move");
    cap(31,546,pad ? "R1 / RB" : "Enter","Start");
    cap(221,546,pad ? "View" : "Shift",section == DIGAMMA_SECTION_GENESIS ? "Mode" : "Select");
    cap(31,584,pad ? "RS" : "Backspace","Back");
    cap(221,584,pad ? "L2 / LT" : "M",u->prefs[MUTE] ? "Unmute" : "Mute");
    if (section == DIGAMMA_SECTION_GENESIS) {
        cap(31,622,pad ? "X" : "A","C");
        cap(221,622,pad ? "LB/RT/Y" : "Q/W/S","X / Y / Z");
    } else {
        if (section == DIGAMMA_SECTION_GBA || section == DIGAMMA_SECTION_SNES)
            cap(31,622,pad ? "LB / RT" : "Q / W","L / R");
        if (section == DIGAMMA_SECTION_SNES) cap(221,622,pad ? "X / Y" : "A / S","X / Y");
    }
    box(31,682,370,47,9,panel);
    label(31,682,370,47,SMALL,lime,pad ? "Release LS to play" : "Release F1 to play",DT_CENTER);
}

const uint8_t *view_draw(const struct ui *u, struct digamma_video video)
{
    if (u->page == PLAY) play_view(u, video);
    else menu_view(u);
    if (u->notice[0]) {
        box(19,535,394,126,12,amber);
        box(21,537,390,122,10,bg);
        label(36,546,360,102,SMALL,amber,u->notice,DT_WORDBREAK | DT_CENTER);
    }
    GdiFlush();
    return pixels;
}
