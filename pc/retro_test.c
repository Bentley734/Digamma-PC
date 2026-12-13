/* Exercise installed cores with Digamma's generated cartridges. SPDX-License-Identifier: GPL-3.0-or-later */
#include "retro.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static size_t audio;

static void capture(const int16_t *samples, size_t frames, unsigned rate, unsigned channels)
{
    assert(samples && frames && rate >= 8000 && rate <= 192000 && channels == 2);
    audio += frames;
}

static uint32_t frame(unsigned count, uint16_t keys)
{
    while (count--) pc_retro_frame(keys);
    struct digamma_video v = pc_retro_pixels();
    assert(v.rgba && v.width && v.height && v.pitch >= v.width * 4);
    uint32_t hash = 0;
    for (unsigned y = 0; y < v.height; ++y)
        for (unsigned x = 0; x < v.width; ++x) {
            const uint8_t *p = v.rgba + y * v.pitch + x * 4;
            assert(p[3] == 255);
            hash = (hash * 16777619u) ^ (p[0] << 16 | p[1] << 8 | p[2]);
        }
    return hash;
}

/* Make the SNES demo retain its red backdrop after B is released. Its cold
 * boot always starts blue, even with a save file. This distinguishes an actual
 * resumed session from a cartridge that simply restarted during suspension. */
static void latched_demo(char *path, const char *scratch)
{
    uint8_t rom[32768];
    FILE *source = fopen(path, "rb");
    assert(source && fread(rom, 1, sizeof rom, source) == sizeof rom);
    fclose(source);
    assert(rom[38] == 0xf0 && rom[39] == 0x13);
    rom[39] += 11; /* BEQ skips the blue branch in cores/snes/tests/snes_test.c. */
    unsigned checksum = rom[0x7fde] + (rom[0x7fdf] << 8) + 11;
    rom[0x7fdc] = ~checksum;
    rom[0x7fdd] = ~checksum >> 8;
    rom[0x7fde] = checksum;
    rom[0x7fdf] = checksum >> 8;
    snprintf(path, DIGAMMA_PATH_CAP, "%s/Digamma-SNES-demo.sfc", scratch);
    FILE *target = fopen(path, "wbx");
    assert(target && fwrite(rom, 1, sizeof rom, target) == sizeof rom);
    fclose(target);
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    setbuf(stdout, NULL);
    static const char *roms[DIGAMMA_SECTION_COUNT] = {
        "GB/Digamma-GB-demo.gb", "GBC/Digamma-GBC-demo.gbc", "GBA/Digamma-GBA-demo.gba",
        "NES/Digamma-NES-demo.nes", "SNES/Digamma-SNES-demo.sfc", "Genesis/Digamma-Genesis-demo.md",
    };
    static const int markers[DIGAMMA_SECTION_COUNT] = {0x6d, 0, 0x3a, 0, 0x5a, 0xa5};
    char empty[DIGAMMA_PATH_CAP];
    snprintf(empty, sizeof empty, "%s/system", argv[1]);
    assert(pc_retro_load(empty, roms[0], NULL, DIGAMMA_SECTION_GB) < 0);
    assert(!pc_retro_pixels().rgba && !pc_retro_save());
    int failures = 0;
    for (unsigned i = 0; i < DIGAMMA_SECTION_COUNT; ++i) {
        char path[DIGAMMA_PATH_CAP], save[DIGAMMA_PATH_CAP];
        snprintf(path, sizeof path, "%s/%s", argv[2], roms[i]);
        if (i == DIGAMMA_SECTION_SNES) latched_demo(path, argv[1]);
        const char *name = i == DIGAMMA_SECTION_SNES ? "Digamma-SNES-demo" : strchr(roms[i], '/') + 1;
        snprintf(save, sizeof save, "%s/saves/%s.srm", argv[1], name);
        assert(!fopen(save, "rb")); /* Tests require an isolated data directory. */
        printf("%s / %s: ", pc_retro_name(i), roms[i]);
        int status = pc_retro_load(argv[1], path, save, i);
        if (status < 0) {
            puts("SKIP (DLL absent)");
            continue;
        }
        if (status > 0) {
            puts(pc_retro_error());
            ++failures;
            continue;
        }
        assert(pc_retro_frame_seconds() > 0.015 && pc_retro_frame_seconds() < 0.021);
        pc_retro_set_audio(capture);
        audio = 0;
        uint32_t first = frame(220, 0);
        struct digamma_video v = pc_retro_pixels();
        printf("%ux%u @ %.2f fps, %zu audio frames, ", v.width, v.height, 1.0 / pc_retro_frame_seconds(), audio);
        assert(audio > 0);
        size_t before = audio;
        pc_retro_set_audio(NULL);
        uint32_t next = frame(10, i == DIGAMMA_SECTION_SNES ? DIGAMMA_B : DIGAMMA_A);
        assert(audio == before);
        assert(first != next);
        assert(!pc_retro_suspend());
        if (markers[i]) {
            FILE *file = fopen(save, "rb");
            assert(file);
            if (i == DIGAMMA_SECTION_GENESIS) fgetc(file);
            assert(fgetc(file) == markers[i]);
            fclose(file);
            printf("save verified, ");
        }
        if (i == DIGAMMA_SECTION_SNES) {
            assert(frame(10, 0) == next);
            assert(!pc_retro_suspend());
            assert(frame(10, 0) == next);
        }
        pc_retro_close();
        assert(!pc_retro_pixels().rgba);
        if (markers[i]) {
            assert(!pc_retro_load(argv[1], path, save, i));
            if (i == DIGAMMA_SECTION_GB || i == DIGAMMA_SECTION_GBA)
                assert(frame(220, 0) == next); /* SRAM changes the image after reload. */
            if (i == DIGAMMA_SECTION_SNES) assert(frame(10, 0) == first);
            pc_retro_close();
        }
        if (i == DIGAMMA_SECTION_GB) {
            char invalid[DIGAMMA_PATH_CAP];
            snprintf(invalid, sizeof invalid, "%s/saves/invalid.srm", argv[1]);
            FILE *file = fopen(invalid, "wbx");
            assert(file && fputc(42, file) == 42 && !fclose(file));
            assert(pc_retro_load(argv[1], path, invalid, i) > 0);
            assert(*pc_retro_error() && !pc_retro_pixels().rgba && !pc_retro_save());
            file = fopen(invalid, "rb");
            assert(file && fgetc(file) == 42 && fgetc(file) == EOF && !fclose(file));
        }
        puts("OK");
    }
    return failures;
}
