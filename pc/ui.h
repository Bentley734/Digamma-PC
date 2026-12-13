/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "emulation.h"
#include "rom_library.h"
#include "player.h"

enum screen { HOME, LIBRARY, SETTINGS, PLAY };
enum option { THEME, SCALING, VIDEO, SWAP, MUTE, BACKEND, OPTIONS };
enum { ROWS = 7, SYSTEMS = DIGAMMA_SECTION_COUNT };

struct ui {
    enum screen page;
    int cursor, first, section, counts[SYSTEMS], pad;
    const char *games[DIGAMMA_ROM_LIMIT];
    uint8_t prefs[OPTIONS];
    char loaded[DIGAMMA_ROM_KEY_MAX + 1], notice[200];
    int retro, help;
};

int view_init(void);
void view_destroy(void);
const uint8_t *view_draw(const struct ui *ui, struct digamma_video video);
