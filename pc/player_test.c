/* Headless UI test using a scratch copy of the generated cartridges.
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "player.c"
#include "sunset.h"
#include <stdlib.h>

#define CHECK(test) do { if (!(test)) { \
    fprintf(stderr, "player_test.c:%d: %s failed (page %d, row %d, %s)\n", \
            __LINE__, #test, ui.page, ui.cursor, ui.notice); \
    exit(1); \
} } while (0)

static const uint8_t *image;
static double now;

/* Drive the real state machine with a synthetic clock and no live devices. */
static int step(unsigned held)
{
    now += 0.02;
    image = NULL;
    int result = tick(now, held, &image);
    CHECK(!audio && (result <= 0 || image));
    return result;
}

static void press(unsigned keys)
{
    CHECK(step(0) >= 0);
    CHECK(step(keys) == 1);
}

static void snapshot(const char *directory, const char *name)
{
    char path[DIGAMMA_PATH_CAP];
    int n = snprintf(path, sizeof path, "%s/%s.bgra", directory, name);
    CHECK(image && n > 0 && n < DIGAMMA_PATH_CAP);
    FILE *file = fopen(path, "wb");
    CHECK(file && fwrite(image, PC_WIDTH * PC_HEIGHT * 4, 1, file) == 1);
    CHECK(!fclose(file));
}

/* An original, ROM-free 160x144 scene for checking pixel scaling and RGB order. */
static void theme_preview(const char *directory)
{
    static uint8_t frame[144][160][4];
    struct ui mock = {.page = PLAY, .prefs = {[THEME] = 1}};
    make_sunset();
    for (int y = 0; y < 144; ++y) for (int x = 0; x < 160; ++x) {
        int z = y - 59, d = abs(x-80);
        uint32_t c = skyline[y < 76 ? y : 75][x+56];
        if (z > 0 && d < 10 + z*2) {
            int stripe = (640/(z+4))%2;
            c = mix(0x663771,0x19152d,z,66);
            if (d >= 6 + z*2) c = stripe ? 0xff7391 : 0xffecd3;
            else if (stripe && abs(d - z*2/3 - 2) <= z/27) c = 0xffeabe;
        }
        /* Rear view of a coupe. */
        int h = y-88;
        if (h >= 0 && h <= 31 && d < 21+h && d < 39) {
            c = 0x170f29;
            if (h < 26 && d < 19+h && d < 37) c = h < 16 ? 0xff5970 : 0xae2966;
            if (h >= 2 && h <= 10 && d < 16+h) c = h%3 ? 0x332555 : 0x684080;
            if (h == 12 && d < 33) c = 0xffcf90;
            if (h >= 16 && h < 23 && d < 35) c = 0x301633;
            if (h >= 17 && h < 21 && d > 12 && d < 33 && d%7) c = 0xff976a;
            if (h >= 19 && h < 24 && d < 6) c = 0xffefc5;
            if (h > 28 && d < 28) c = 0x241633;
        }
        uint8_t *p = frame[y][x];
        p[0] = c >> 16; p[1] = c >> 8; p[2] = c; p[3] = 255;
    }
    image = view_draw(&mock, (struct digamma_video){frame[0][0], 160, 144, sizeof frame[0]});
    CHECK(image[0] == frame[0][0][2] && image[2] == frame[0][0][0]);
    CHECK(image[4*(778*PC_WIDTH-1)] == frame[143][159][2]);
    snapshot(directory, "theme-preview");
}

/* Exercise dense and empty layouts without adding files to the ROM library. */
static void mock_views(const char *directory)
{
    struct ui mock = {
        .page = HOME, .cursor = SYSTEMS + 1, .pad = 1,
        .counts = {107, 9, 21, 16, 74, 23},
        .loaded = "SNES/Juniper Vale and the Clockwork Observatory (Moonrise Edition).sfc"
    };
    struct digamma_video blank = {0};
    image = view_draw(&mock, blank);
    snapshot(directory, "resume");

    mock.page = LIBRARY;
    mock.section = DIGAMMA_SECTION_SNES;
    mock.first = ROWS;
    mock.cursor = mock.first + 3;
    const char *shelf[] = {
        "SNES/Harbor of Echoes.sfc", "SNES/Ice Lantern.sfc", "SNES/Jellyfish Regatta.sfc",
        mock.loaded, "SNES/Kitepost Express.sfc", "SNES/Lunar Orchard.sfc", "SNES/Mango Skies.sfc"
    };
    memcpy(mock.games + mock.first, shelf, sizeof shelf);
    image = view_draw(&mock, blank);
    snapshot(directory, "shelf");

    mock = (struct ui){.page = LIBRARY, .section = DIGAMMA_SECTION_GBA};
    image = view_draw(&mock, blank);
    snapshot(directory, "empty");

    mock = (struct ui){.page = SETTINGS, .cursor = BACKEND, .prefs = {[BACKEND] = 1}};
    image = view_draw(&mock, blank);
    snapshot(directory, "cores");
    mock.cursor = THEME;
    mock.prefs[THEME] = mock.prefs[MUTE] = 1;
    image = view_draw(&mock, blank);
    snapshot(directory, "purple");

    mock.page = PLAY;
    mock.pad = mock.help = 1;
    strcpy(mock.loaded, "Genesis/Copper Comet Rally - Midnight at the Mercury Speedway.md");
    /* Synthetic color bars in the Genesis display area. */
    static const uint8_t bars[][4] = {
        {36, 35, 69, 255}, {86, 61, 132, 255}, {176, 87, 160, 255},
        {243, 134, 116, 255}, {255, 197, 131, 255}
    };
    uint8_t screen[7][10][4];
    for (int y = 0; y < 7; ++y)
        for (int x = 0; x < 10; ++x) memcpy(screen[y][x], bars[x / 2], 4);
    image = view_draw(&mock, (struct digamma_video){screen[0][0], 10, 7, sizeof screen[0]});
    snapshot(directory, "pad-help");

    mock = (struct ui){
        .page = HOME, .cursor = DIGAMMA_SECTION_GBC, .counts = {14, 8, 5, 21, 7, 3},
        .notice = "Could not save cartridge progress. Check the saves folder for write access "
                  "and available space before switching games."
    };
    image = view_draw(&mock, blank);
    snapshot(directory, "notice");
}

/* Compare the glass and the bezel independently, ignoring the unused byte. */
static uint32_t sample(int y0)
{
    uint32_t hash = 0;
    for (int y = y0; y < y0 + 500; y += 7)
        for (int x = 80; x < PC_WIDTH - 80; x += 11) {
            const uint8_t *p = image + 4 * (PC_WIDTH * y + x);
            hash = hash * 16777619u ^ (p[0] | p[1] << 8 | p[2] << 16);
        }
    return hash;
}

int main(int argc, char **argv)
{
    CHECK(argc == 2 && init() && lock != INVALID_HANDLE_VALUE);
    CHECK(library.count == SYSTEMS && !ui.loaded[0]);
    for (int i = 0; i < SYSTEMS; ++i) CHECK(ui.counts[i] == 1);

    CHECK(step(CONFIRM) == 1 && !armed && ui.page == HOME && !ui.cursor);
    snapshot(argv[1], "home");
    CHECK(step(CONFIRM) == 0 && !armed);
    CHECK(step(0) == 0 && armed);
    press(DIGAMMA_UP);
    CHECK(ui.cursor == SYSTEMS);
    for (int i = 0; i < 15; ++i) CHECK(step(DIGAMMA_UP) == 0);
    for (int i = 0; i < 5; ++i) CHECK(step(DIGAMMA_UP) >= 0);
    CHECK(ui.cursor == SYSTEMS - 1);
    press(DIGAMMA_DOWN);
    press(CONFIRM);
    CHECK(ui.page == SETTINGS && ui.cursor == THEME);
    snapshot(argv[1], "settings");

    /* Fix the backend for reproducible frames, even without optional DLLs. */
    press(DIGAMMA_UP);
    press(CONFIRM);
    press(DIGAMMA_UP);
    press(CONFIRM);
    CHECK(ui.cursor == MUTE && ui.prefs[MUTE] && ui.prefs[BACKEND]);
    press(BACK);
    press(DIGAMMA_DOWN);
    press(CONFIRM);
    press(REFRESH);
    CHECK(ui.page == LIBRARY && ui.section == DIGAMMA_SECTION_GB && !ui.cursor);
    snapshot(argv[1], "library");
    press(CONFIRM | DIGAMMA_A);
    CHECK(ui.page == PLAY && !armed && !ui.retro && ui.loaded[0]);
    CHECK(step(DIGAMMA_A) == 0 && !armed);
    for (int i = 0; i < 16; ++i) CHECK(step(0) == 1 && armed);
    snapshot(argv[1], "pocket-black");
    uint32_t original = sample(100), black = sample(900);
    CHECK(step(HELP) == 1 && ui.help && sample(900) != black);
    snapshot(argv[1], "help");
    double paused = next_frame;
    CHECK(step(HELP) == 0 && next_frame == paused);
    CHECK(step(0) == 1 && !ui.help);

    /* The homebrew GB demo scrolls on A and writes 0x6d to battery RAM. */
    for (int i = 0; i < 8; ++i) CHECK(step(DIGAMMA_A) == 1);
    CHECK(sample(100) != original);
    CHECK(!digamma_update(0, NULL) && !visible && !armed);
    char path[DIGAMMA_PATH_CAP];
    CHECK(!digamma_rom_path(path, saves, digamma_rom_basename(ui.loaded), ".sav"));
    FILE *battery = fopen(path, "rb");
    CHECK(battery && fgetc(battery) == 0x6d);
    fclose(battery);
    CHECK(step(BACK) == 1 && !armed && ui.page == PLAY);
    press(BACK);
    CHECK(ui.page == LIBRARY);
    press(BACK);
    CHECK(ui.page == HOME && !ui.cursor);
    press(DIGAMMA_UP);
    CHECK(ui.cursor == SYSTEMS + 1);
    press(DIGAMMA_UP);
    press(CONFIRM);
    press(DIGAMMA_RIGHT);
    CHECK(ui.prefs[THEME] == 1);
    press(BACK);
    press(DIGAMMA_DOWN);
    press(CONFIRM);
    CHECK(ui.page == PLAY && !armed && step(0) == 1);
    CHECK(sample(900) != black);
    snapshot(argv[1], "atomic-purple");
    press(BACK);
    CHECK(ui.page == HOME && ui.cursor == SYSTEMS + 1);

    /* Switching backends unloads the old game. Try preferred or fallback. */
    press(DIGAMMA_UP);
    press(CONFIRM);
    press(DIGAMMA_UP);
    press(CONFIRM);
    CHECK(!ui.prefs[BACKEND] && !ui.loaded[0]);
    press(BACK);
    press(DIGAMMA_DOWN);
    press(CONFIRM);
    press(CONFIRM);
    CHECK(ui.page == PLAY && step(0) == 1 && armed);
    digamma_shutdown();
    CHECK(init() && lock != INVALID_HANDLE_VALUE);
    CHECK(ui.prefs[MUTE] && ui.prefs[THEME] == 1 && !ui.prefs[BACKEND]);
    CHECK(step(0) == 1 && step(EXIT_APP) == -1);
    mock_views(argv[1]);
    theme_preview(argv[1]);
    digamma_shutdown();
    puts("Player menus, release gates, themes, gameplay, suspend, saves and resume passed.");
    return 0;
}
