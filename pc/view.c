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
/* Artwork is bottom aligned. A framed skin supplies the entire background,
 * including the black margins around its inset display. */
enum { DISPLAY_HEIGHT = 778, PANEL_HEIGHT = PC_HEIGHT - DISPLAY_HEIGHT };
struct layout { int art_height, x, y, w, h; };
static const struct layout panel = {PANEL_HEIGHT, 0, 0, PC_WIDTH, DISPLAY_HEIGHT};
static const struct layout plain = {0, 0, 0, PC_WIDTH, PC_HEIGHT};
static const struct layout gba_sp = {PC_HEIGHT, 102, 108, 660, 440};
static struct skin {
    const char *name;
    const struct layout *layout;
    const uint8_t *art;
} skins[SKIN_COUNT] = {
    [SKIN_BLACK]        = {"Pocket Black", &panel, NULL},
    [SKIN_PURPLE]       = {"Atomic Purple", &panel, NULL},
    [SKIN_PLAIN]        = {"Plain", &plain, NULL},
    [SKIN_PIKACHU]      = {"Pikachu", &panel, NULL},
    [SKIN_BULBASAUR]    = {"Bulbasaur", &panel, NULL},
    [SKIN_CHARMANDER]   = {"Charmander", &panel, NULL},
    [SKIN_SQUIRTLE]     = {"Squirtle", &panel, NULL},
    [SKIN_RAYQUAZA_SP]  = {"Rayquaza SP", &gba_sp, NULL}
};
#include "surfaces.h"

enum { TITLE, COMPACT, BODY, SMALL, MONO, BRAND, NUMBER, FONTS };
static HFONT typefaces[MENU_STYLES][FONTS];
static HFONT *fonts;
static enum menu_style style;
struct palette {
    COLORREF background, panel, line, faint, text, secondary, accent, focus, on_focus, key, warning;
};
static const struct palette palettes[] = {
    [IPHONE] = {
        INK(0xf2f2f7), INK(0xffffff), INK(0xdcdce1), INK(0x93939e), INK(0x121216),
        INK(0x5e5e69), INK(0x0065db), INK(0x0074ed), INK(0xffffff), INK(0xe1e3ed), INK(0x9e4300)
    },
    [ANDROID] = {
        INK(0x0e1513), INK(0x1c2623), INK(0x37433f), INK(0x95aba2), INK(0xe2eae5),
        INK(0xb2c5bd), INK(0x97efcb), INK(0xa2f2d0), INK(0x043828), INK(0x293d36), INK(0xffcd88)
    },
    [LIQUID_GLASS] = {
        INK(0x0a2045), INK(0x173765), INK(0x53779c), INK(0xb1d5f7), INK(0xffffff),
        INK(0xd9edff), INK(0xacfcff), INK(0xe0f6ff), INK(0x082554), INK(0x234976), INK(0xffdd92)
    },
    [VAPORWAVE] = {
        INK(0x0e101b), INK(0x1f2334), INK(0x32374e), INK(0x7d86a2), INK(0xf6f7fa),
        INK(0xbcc3da), INK(0xc8fc6b), INK(0xc8fc6b), INK(0x0e101b), INK(0x2b3044), INK(0xffc16f)
    },
};
static const struct palette *look;
static const char *systems[] = {"Game Boy", "Game Boy Color", "Game Boy Advance",
                               "NES", "Super Nintendo", "Sega Genesis"};
static const char *builtins[] = {"binjgb", "binjgb", "mGBA", "FCEUmm", "LakeSnes", "ClownMDEmu"};

void view_destroy(void)
{
    if (old_bitmap) SelectObject(dc, old_bitmap);
    if (bitmap) DeleteObject(bitmap);
    if (dc) DeleteDC(dc);
    free(glass);
    glass = NULL;
    for (int s = 0; s < MENU_STYLES; ++s) for (int i = 0; i < FONTS; ++i) {
        if (typefaces[s][i]) DeleteObject(typefaces[s][i]);
        typefaces[s][i] = NULL;
    }
    dc = NULL;
    old_bitmap = bitmap = NULL;
    pixels = NULL;
}

int view_init(void)
{
    HMODULE module = (HMODULE)&__ImageBase;
    for (int i = 0; i < SKIN_COUNT; ++i) {
        int height = skins[i].layout->art_height;
        if (!height) continue;
        HRSRC resource = FindResourceA(module, MAKEINTRESOURCEA(10+i), RT_RCDATA);
        if (!resource || SizeofResource(module, resource) != (DWORD)(PC_WIDTH * height * 4)) return 0;
        skins[i].art = LockResource(LoadResource(module, resource));
        if (!skins[i].art) return 0;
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
    static const int sizes[MENU_STYLES][FONTS] = {
        [IPHONE] = {40,30,20,17,15,18,19}, [ANDROID] = {40,30,20,17,15,17,16},
        [LIQUID_GLASS] = {41,30,20,17,15,18,19}, [VAPORWAVE] = {41,29,21,17,15,17,19}
    };
    for (int s = 0; s < MENU_STYLES; ++s) for (int i = 0; i < FONTS; ++i) {
        int mono = s == VAPORWAVE && i >= MONO;
        int weight = i == TITLE || i == COMPACT ? (s == ANDROID ? FW_NORMAL : FW_BOLD) :
                     mono ? FW_BOLD : i == BODY || i == NUMBER ? FW_NORMAL : FW_SEMIBOLD;
        if (s == VAPORWAVE && i == BODY) weight = FW_SEMIBOLD;
        typefaces[s][i] = CreateFontW(-2 * sizes[s][i], 0, 0, 0, weight,
                               0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               ANTIALIASED_QUALITY, DEFAULT_PITCH, mono ? L"Consolas" : L"Segoe UI");
        if (!typefaces[s][i]) goto fail;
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
#include "mobile_icons.h"

static int measure(const char *text, int font)
{
    SIZE size;
    SelectObject(dc, fonts[font]);
    GetTextExtentPoint32A(dc, text, (int)strlen(text), &size);
    return (size.cx+1)/2;
}

static void symbol_at(int x, int y, enum symbol id, COLORREF color)
{
    if (style == VAPORWAVE) glyph(x,y,id,color);
    else mobile_glyph(x,y,id,color);
}

static void chevron(int x, int y, int direction, COLORREF ink)
{
    if (style == VAPORWAVE) {
        for (int i = -3; i <= 3; i++)
            box(x + direction*(3-abs(i))*2, y+2*i-1, 3, 3, 0, ink);
        return;
    }
    GdiFlush();
    for (int j = -15; j <= 15; ++j) for (int i = -4; i <= 16; ++i) {
        float t = max(0,min(12,(i-abs(j)+12)*0.5f));
        float a = i-t, b = abs(j)+t-12;
        uint32_t *p = (uint32_t *)pixels + (y*2+j)*PC_WIDTH+x*2+i*direction;
        *p = tint(*p,INK(ink),2.8f-sqrtf(a*a+b*b));
    }
}

static void cap(int x, int y, const char *key, const char *action)
{
    int w = max(29, measure(key, MONO)+15);
    if (style == VAPORWAVE) {
        box(x,y,w,26,5,INK(0x4d536c));
        box(x,y,w,24,5,look->key);
    } else round_box(x,y,w,26,style == IPHONE ? 7 : 13,look->key);
    label(x,y-1,w,26,MONO,style == VAPORWAVE ? look->text : look->accent,key,DT_CENTER);
    label(x+w+9,y-2,184-w,29,SMALL,look->secondary,action,DT_LEFT);
}

static void commands(const struct ui *u)
{
    int pad = u->pad, library = u->page == LIBRARY, home = u->page == HOME;
    if (style == LIQUID_GLASS) lens(13,666,406,90,26,0);
    else if (style != ANDROID) box(23,668,386,1,0,look->line);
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

/* Material-style rosette, drawn at the phone's native resolution. */
static void rosette(int x, int y, enum symbol id)
{
    GdiFlush();
    for (int j = -84; j <= 84; ++j) for (int i = -84; i <= 84; ++i) {
        float a = atan2f((float)j,(float)i);
        float r = sqrtf((float)(i*i+j*j));
        float extent = 76 + 6*cosf(10*a);
        uint32_t *p = (uint32_t *)pixels + (2*y+j)*PC_WIDTH+2*x+i;
        *p = tint(*p,0x224d3e,extent-r);
        if (r < 56) {
            int samples = 0;
            for (int v = 0; v < 2; v++) for (int u = 0; u < 2; u++) {
                float a = (i+u*0.5f)*0.26f, b = (j+v*0.5f)*0.26f;
                samples += mi_glyph(a*0.96f-b*0.28f,a*0.28f+b*0.96f,id);
            }
            *p = mix(*p,INK(look->accent),samples,4);
        }
    }
}

static void heading(const char *title, const char *sub, enum symbol emblem)
{
    int compact = measure(title,TITLE) > 265;
    int font = compact ? COMPACT : TITLE;
    if (style == VAPORWAVE) {
        glyph(37,36,CART,look->accent);
        SetTextCharacterExtra(dc,4);
        label(59,21,167,30,BRAND,look->accent,"DIGAMMA",DT_LEFT);
        SetTextCharacterExtra(dc,0);
        label(26,51,375,56,font,look->background,title,DT_LEFT);
    } else {
        if (style == ANDROID) {
            if (!compact) rosette(359,77,emblem);
            label(27,19,200,30,BRAND,look->accent,"Digamma",DT_LEFT);
        } else {
            mobile_glyph(38,35,PAD,look->accent);
            label(57,19,200,30,BRAND,look->accent,"Digamma",DT_LEFT);
        }
    }
    label(25,49,389,56,font,look->text,title,DT_LEFT);
    label(27,102,350,30,SMALL,look->secondary,sub,DT_LEFT);
}

/* Return the centerline of a row. The first six systems form a group,
 * with settings and resume actions below. Keep space for preview and help. */
static int tile(const struct ui *u, int row, int count, int selected)
{
    int settings = u->page == SETTINGS, home = u->page == HOME;
    int y = 151 + row*(settings ? 54 : 63);
    int h = settings ? 48 : 55;
    int first = !row || (home && row >= SYSTEMS);
    int last = row == count-1 || (home && row >= SYSTEMS-1);
    COLORREF fill = selected ? look->focus : look->panel;
    switch (style) {
    case IPHONE:
        h = settings ? 53 : 60;
        y = 149 + h*row + (home && row >= SYSTEMS ? 16 + (row-SYSTEMS)*9 : 0);
        surface(19,y,394,h,first ? 17 : 0,last ? 17 : 0,fill,fill);
        int previous = settings ? (int)option_at_row(row-1) : row-1+(home ? 0 : u->first);
        if (!first && !selected && previous != u->cursor) {
            SetDCBrushColor(dc,look->line);
            Rectangle(dc,158,2*y,827,2*y+2);
        }
        break;
    case ANDROID: {
        int r = selected ? h/2 : 6;
        surface(16,y,400,h,first ? h/2 : r,last ? h/2 : r,fill,fill);
        break;
    }
    case LIQUID_GLASS:
        lens(17,y,398,h,settings ? 19 : 23,selected);
        break;
    default:
        box(20,y,392,h,11,selected ? INK(0x7cb14c) : look->line);
        box(21,y+1,390,selected ? h-4 : h-2,10,fill);
        break;
    }
    return y+h/2;
}

/* A separate visual language for each mobile style, with stable system colors. */
static void badge(int x, int y, int system, enum symbol id, int selected, int color)
{
    static const COLORREF top[] = {
        INK(0x71d847), INK(0x20d0ed), INK(0xad7dff), INK(0xff6765),
        INK(0xffb73b), INK(0x538eff), INK(0xadb2bc), INK(0x47dc90)
    };
    static const COLORREF bottom[] = {
        INK(0x14ae4a), INK(0x0087dc), INK(0x6c48ef), INK(0xec2957),
        INK(0xff7714), INK(0x2f42c8), INK(0x666c7c), INK(0x12a772)
    };
    static const COLORREF tones[] = {
        INK(0xbdeec4), INK(0xa7e9f1), INK(0xdac6ff), INK(0xffb9b3),
        INK(0xffdca4), INK(0xb1ccff), INK(0xc3ccc8), INK(0x80f1bd)
    };
    COLORREF ink = selected ? look->on_focus : look->secondary;
    if (style == VAPORWAVE) {
        if (system >= 0) device(x,y,system);
        else glyph(x,y,id,id == RESUME && !selected ? look->accent : ink);
        return;
    }
    if (style == IPHONE) {
        surface(x-18,y-18,36,36,9,9,top[color],bottom[color]);
        ink = INK(0xffffff);
    } else if (style == ANDROID) {
        COLORREF circle = selected ? look->on_focus : INK(mix(0x172622,INK(tones[color]),1,7));
        round_box(x-19,y-19,38,38,19,circle);
        ink = selected ? look->focus : tones[color];
    } else ink = selected ? look->on_focus : look->text;
    if (system >= 0) mobile_device(x,y,system,ink);
    else mobile_glyph(x,y,id,ink);
}

static void home_view(const struct ui *u)
{
    int total = 0;
    char text[80];
    for (int i = 0; i < SYSTEMS; i++) total += u->counts[i];
    snprintf(text,sizeof text,"%d cartridge%s",total,total == 1 ? "" : "s");
    heading("Library",text,PAD);
    int rows = SYSTEMS+1+!!u->loaded[0];
    for (int i = 0; i < rows; ++i) {
        int active = u->cursor == i, y = tile(u,i,rows,active);
        int resume = i == SYSTEMS+1;
        COLORREF ink = active ? look->on_focus : look->text;
        COLORREF sub = active ? look->on_focus : look->secondary;
        badge(51,y,i < SYSTEMS ? i : -1,resume ? RESUME : GEAR,active,i);
        const char *name = i < SYSTEMS ? systems[i] : resume ? "Resume game" : "Settings";
        label(83,y-(resume ? 25 : 19),245,resume ? 28 : 38,BODY,ink,name,DT_LEFT);
        if (i < SYSTEMS) {
            snprintf(text,sizeof text,"%d",u->counts[i]);
            if (style == ANDROID) {
                round_box(326,y-13,43,26,13,active ? INK(0x79dbb3) : look->key);
                label(326,y-14,43,26,NUMBER,sub,text,DT_CENTER);
            } else label(316,y-18,48,36,NUMBER,sub,text,DT_RIGHT);
        } else if (resume)
            label(83,y+1,282,22,MONO,sub,digamma_rom_basename(u->loaded),DT_LEFT);
        chevron(382,y,1,active ? ink : look->faint);
    }
    if (!total && !u->loaded[0])
        label(25,592,382,55,SMALL,look->secondary,"Add games to roms, then refresh.",DT_CENTER);
}

static const char *style_names[MENU_STYLES] = {"iPhone","Android","Liquid Glass","Vaporwave"};

static void style_picker(void)
{
    /* Small matching previews complement the immediate full-screen change. */
    for (int i = 0; i < MENU_STYLES; ++i) {
        const struct palette *p = &palettes[i];
        int x = 23+i*98;
        int r = i == ANDROID || i == LIQUID_GLASS ? 10 : 4;
        round_box(x,543,92,71,14,i == (int)style ? look->accent : look->line);
        surface(x+3,546,86,65,11,11,i == LIQUID_GLASS ? INK(0x2786c9) :
                i == VAPORWAVE ? INK(0xb4539e) : p->background,p->background);
        round_box(x+12,555,34,5,2,p->text);
        for (int k = 0; k < 2; ++k) {
            int y = 566+k*19;
            COLORREF ink = k ? p->secondary : p->on_focus;
            round_box(x+11,y,70,16,min(8,r),k ? p->panel : p->focus);
            round_box(x+16,y+4,8,8,i == ANDROID ? 4 : 2,k && i == IPHONE ? p->focus : ink);
            round_box(x+29,y+6,31-5*k,4,2,ink);
        }
        label(x-3,617,98,28,MONO,i == (int)style ? look->accent : look->secondary,style_names[i],DT_CENTER);
    }
}

/* Show the full panels so bottom-corner artwork remains visible. The
 * neighboring panels follow the same wraparound order as the controls. */
static void skin_picker(int selected)
{
    BITMAPINFO info = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
        .biWidth = PC_WIDTH, .biPlanes = 1, .biBitCount = 32}};
    SetStretchBltMode(dc,HALFTONE);
    SetBrushOrgEx(dc,0,0,NULL);
    for (int offset = -1; offset <= 1; ++offset) {
        int i = (selected+offset+SKIN_COUNT)%SKIN_COUNT;
        int center = 216+offset*134;
        int w = offset ? 82 : 104, h = (w*PANEL_HEIGHT+PC_WIDTH/2)/PC_WIDTH;
        int height = skins[i].layout->art_height;
        if (height > PANEL_HEIGHT) w = (h*PC_WIDTH+height/2)/height;
        int x = center-w/2, y = 584-h/2;
        round_box(x-5,y-5,w+10,h+10,10,offset ? look->line : look->accent);
        round_box(x-2,y-2,w+4,h+4,7,look->background);
        if (skins[i].art) {
            info.bmiHeader.biHeight = -height;
            StretchDIBits(dc,2*x,2*y,2*w,2*h,0,0,PC_WIDTH,height,
                          skins[i].art,&info,DIB_RGB_COLORS,SRCCOPY);
        } else {
            symbol_at(center,584,SCREEN,look->secondary);
        }
        label(center-64,634,128,26,MONO,offset ? look->secondary : look->accent,skins[i].name,DT_CENTER);
    }
    chevron(148,584,-1,look->secondary);
    chevron(284,584,1,look->secondary);
}

static void settings_view(const struct ui *u)
{
    static const char *names[] = {"Game skin","Scale","Video","Buttons","Audio","Cores","Menu style"};
    static const char *values[OPTIONS][2] = {
        [SCALING] = {"Fit","Integer"}, [VIDEO] = {"Native","30 FPS"},
        [SWAP] = {"Standard","Swap A / B"}, [MUTE] = {"On","Muted"},
        [BACKEND] = {"Preferred","Built-in"}
    };
    static const enum symbol icons[] = {PALETTE,SCALE,SCREEN,PAD,SPEAKER,CHIP,STYLE};
    static const int colors[] = {4,1,5,2,3,6,0};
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
    heading("Settings","Saved automatically",GEAR);
    for (int row = 0; row < OPTIONS; ++row) {
        int i = option_at_row(row), active = u->cursor == i, y = tile(u,row,OPTIONS,active);
        COLORREF ink = active ? look->on_focus : look->text;
        badge(51,y,-1,i == MUTE && u->prefs[MUTE] ? MUTED : icons[i],active,colors[i]);
        const char *value = i == MENU_STYLE ? style_names[style] :
                            i == THEME ? skins[u->prefs[i]].name : values[i][u->prefs[i]];
        int w = measure(value,SMALL)+3;
        label(82,y-20,266-w,40,BODY,ink,names[i],DT_LEFT);
        label(369-w,y-20,w,40,SMALL,active ? ink : look->secondary,value,DT_RIGHT);
        chevron(382,y,1,active ? ink : look->faint);
        if (active) chevron(356-w,y,-1,ink);
    }
    if (u->cursor == MENU_STYLE) {
        style_picker();
    } else if (u->cursor == THEME) {
        skin_picker(u->prefs[THEME]);
    } else {
        label(27,539,365,28,MONO,look->accent,"ABOUT THIS SETTING",DT_LEFT);
        label(27,572,370,82,SMALL,look->secondary,notes[u->cursor][u->prefs[u->cursor]],DT_WORDBREAK);
    }
}

static void shelf_view(const struct ui *u)
{
    int n = u->counts[u->section];
    char text[96];
    if (n) snprintf(text,sizeof text,"Cartridge %d of %d",u->cursor+1,n);
    else snprintf(text,sizeof text,"No cartridges");
    heading(systems[u->section],text,CART);
    if (!n) {
        if (style == LIQUID_GLASS) lens(19,278,394,156,26,0);
        symbol_at(216,312,CART,look->accent);
        label(22,334,388,45,BODY,look->text,"This shelf is empty",DT_CENTER);
        snprintf(text,sizeof text,"Add games to roms/%s and refresh.",digamma_section_folder(u->section));
        label(20,380,392,36,SMALL,look->secondary,text,DT_CENTER);
        return;
    }
    int rows = min(n-u->first,ROWS);
    for (int i = u->first; i < u->first+rows; ++i) {
        int active = u->cursor == i, y = tile(u,i-u->first,rows,active);
        int loaded = !strcmp(u->loaded,u->games[i]);
        COLORREF ink = active ? look->on_focus : look->text;
        symbol_at(49,y,loaded ? RESUME : CART,active ? ink : loaded ? look->accent : look->faint);
        char title[DIGAMMA_ROM_NAME_MAX+1];
        snprintf(title,sizeof title,"%s",digamma_rom_basename(u->games[i]));
        char *suffix = strrchr(title,'.');
        if (suffix && suffix != title) *suffix = '\0';
        label(79,y-18,293,36,measure(title,BODY) > 293 ? SMALL : BODY,ink,title,DT_LEFT);
        chevron(382,y,1,active ? ink : look->faint);
    }
    const char *file = digamma_rom_basename(u->games[u->cursor]);
    label(25,599,382,59,MONO,look->secondary,file,DT_WORDBREAK | DT_EDITCONTROL | DT_END_ELLIPSIS);
}

static void menu_view(const struct ui *u)
{
    if (style == LIQUID_GLASS) make_glass();
    if (style == LIQUID_GLASS && glass) memcpy(pixels,glass->full,sizeof glass->full);
    else if (style == VAPORWAVE) {
        paint_sunset(pixels);
        box(0,SKY_H*2,432,768-SKY_H*2,0,look->background);
    } else box(0,0,432,768,0,look->background);
    if (u->page == HOME) home_view(u);
    else if (u->page == SETTINGS) settings_view(u);
    else shelf_view(u);
    commands(u);
}

static void play_view(const struct ui *u, struct digamma_video v)
{
    const struct skin *skin = &skins[u->prefs[THEME]];
    const struct layout *area = skin->layout;
    int unframed = PC_HEIGHT - area->art_height;
    uint32_t *screen = (uint32_t *)pixels;
    for (int i = 0; i < unframed*PC_WIDTH; ++i) screen[i] = 0xff000000;
    if (skin->art) memcpy(screen + unframed*PC_WIDTH,skin->art,area->art_height*PC_WIDTH*4);
    if (v.rgba && v.width && v.height && v.pitch >= 4*v.width) {
        double scale = (double)area->w/v.width;
        if (scale*v.height > area->h) scale = (double)area->h/v.height;
        if (u->prefs[SCALING] && scale >= 1) scale = (int)scale;
        int w = (int)(v.width*scale+0.5), h = (int)(v.height*scale+0.5);
        int x0 = area->x+(area->w-w)/2, y0 = area->y+(area->h-h)/2;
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
    const char *name = section >= SYSTEMS ? "" : u->retro ? pc_retro_name(section) : builtins[section];
    if (style == LIQUID_GLASS) {
        make_glass();
        lens(12,401,408,349,28,0);
    } else {
        round_box(12,401,408,349,22,look->line);
        round_box(13,402,406,347,21,look->background);
    }
    symbol_at(43,430,PAUSE,look->accent);
    label(65,413,206,34,MONO,look->accent,"PAUSED",DT_LEFT);
    label(207,413,190,34,MONO,look->secondary,name,DT_RIGHT);
    label(32,445,369,37,BODY,look->text,digamma_rom_basename(u->loaded),DT_LEFT);
    box(32,489,365,1,0,look->line);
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
    round_box(31,682,370,47,style == ANDROID ? 23 : 10,look->panel);
    label(31,682,370,47,SMALL,look->accent,pad ? "Release LS to play" : "Release F1 to play",DT_CENTER);
}

const uint8_t *view_draw(const struct ui *u, struct digamma_video video)
{
    style = u->prefs[MENU_STYLE] < MENU_STYLES ? u->prefs[MENU_STYLE] : IPHONE;
    fonts = typefaces[style];
    look = &palettes[style];
    if (u->page == PLAY) play_view(u, video);
    else menu_view(u);
    if (u->notice[0]) {
        box(19,535,394,126,12,look->warning);
        box(21,537,390,122,10,look->background);
        label(36,546,360,102,SMALL,look->warning,u->notice,DT_WORDBREAK | DT_CENTER);
    }
    GdiFlush();
    return pixels;
}
