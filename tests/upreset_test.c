/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Host tests for the compact 64-step user preset format and its 16-step legacy-bank migration. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define __attribute__(x)
#define UP_HOST 1
#include "../firmware/src/core.h"

static uint8_t nor[0x100000];
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off) { memset(nor + off, 0xFF, 4096); return 0; }
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    const uint8_t *s = src;
    uint32_t i;
    for (i = 0; i < n; i++) nor[off + i] &= s[i];
    return 0;
}
#include "../firmware/src/storage.c"
#include "../firmware/src/upreset.c"

static int check(const char *what, int ok)
{
    printf("%-52s %s\n", what, ok ? "ok" : "FAIL");
    return ok ? 0 : 1;
}
static void v14(uint8_t *a, int32_t value)
{
    uint32_t u = (uint32_t)(value + 8192);
    a[0] = (uint8_t)(u & 127u);
    a[1] = (uint8_t)((u >> 7) & 127u);
}
static uint32_t frame64(uint8_t *a, uint32_t slot, uint32_t engine, const char *name,
                        int grid, uint32_t category)
{
    uint32_t n = 0, i;
    uint8_t hit[64] = {0}, acc[64] = {0}, note[64] = {0}, flags[64] = {0};
    a[n++] = (uint8_t)slot; a[n++] = (uint8_t)engine;
    for (i = 0; name[i]; i++) a[n++] = (uint8_t)name[i];
    a[n++] = 0;
    for (i = 0; i < P_COUNT; i++) { uint8_t v[2]; v14(v, (int32_t)i - 40); a[n++] = v[0]; a[n++] = v[1]; }
    if (grid) {
        hit[0] = 0x81; acc[0] = 0x80;
        hit[15] = 0x55; acc[15] = 0x11;
        hit[16] = 0x08; acc[16] = 0x08;
        hit[63] = 0x80; acc[63] = 0x80;
        for (i = 0; i < 16u; i++) { a[n++] = hit[i] & 127u; a[n++] = acc[i] & 127u; }
        a[n++] = 1u;
        for (i = 0; i < 16u; i++) a[n++] = (uint8_t)((hit[i] >> 7) | ((acc[i] >> 7) << 1));
        a[n++] = (uint8_t)category;
        a[n++] = 64u;
        for (i = 16u; i < 64u; i++) { a[n++] = hit[i] & 127u; a[n++] = acc[i] & 127u; }
        for (i = 16u; i < 64u; i++) a[n++] = (uint8_t)((hit[i] >> 7) | ((acc[i] >> 7) << 1));
    } else {
        note[0] = 60; flags[0] = SF_ACCENT | SF_SLIDE;
        note[15] = 75; flags[15] = SF_RATCH;
        note[16] = 77; flags[16] = SF_ACCENT;
        note[63] = 91; flags[63] = SF_RATCH | SF_SLIDE;
        for (i = 0; i < 16u; i++) { a[n++] = note[i]; a[n++] = flags[i]; }
        a[n++] = 0u;
        for (i = 0; i < 16u; i++) a[n++] = 0u;
        a[n++] = (uint8_t)category;
        a[n++] = 64u;
        for (i = 16u; i < 64u; i++) { a[n++] = note[i]; a[n++] = flags[i]; }
        for (i = 16u; i < 64u; i++) a[n++] = 0u;
    }
    return n;
}
static uint32_t frame16(uint8_t *a, uint32_t slot, uint32_t engine, int grid, int category)
{
    uint32_t n = 0, i;
    a[n++] = (uint8_t)slot; a[n++] = (uint8_t)engine;
    a[n++] = 'L'; a[n++] = 'E'; a[n++] = 'G'; a[n++] = 'A'; a[n++] = 'C'; a[n++] = 'Y'; a[n++] = 0;
    for (i = 0; i < P_COUNT; i++) { uint8_t v[2]; v14(v, (int32_t)i - 32); a[n++] = v[0]; a[n++] = v[1]; }
    for (i = 0; i < 16u; i++) { a[n++] = (uint8_t)(grid ? (i == 0 ? 0x81u : i == 15 ? 0x08u : 0u) : (i == 15 ? 72u : 0u)); a[n++] = (uint8_t)(grid ? (i == 0 ? 0x80u : 0u) : (i == 15 ? SF_RATCH : 0u)); }
    if (grid) {
        a[n++] = 1u;
        for (i = 0; i < 16u; i++) a[n++] = (uint8_t)(i == 0 ? 3u : 0u);
    }
    if (category >= 0) a[n++] = (uint8_t)category;
    return n;
}
int main(void)
{
    uint8_t a[640];
    up_rec_t r, got;
    uint32_t n, slot = 99, i;
    int bad = 0, len, ok;
    memset(nor, 0xFF, sizeof nor);
    memset(up_bank, 0, sizeof up_bank);

    n = frame64(a, 5, 2, "LONG BASS", 0, CAT_RENE_WISE);
    bad += check("64-step note UP_PUT parses", up_parse(a, n, &r, &slot) == 0 &&
                 slot == 5u && up_version(&r) == UP_VER && up_valid(&r) && r.np == P_COUNT);
    {
        uint8_t note, flags;
        up_pat_note_get(&r, 0, &note, &flags);
        ok = note == 60u && flags == (SF_ACCENT | SF_SLIDE);
        up_pat_note_get(&r, 15, &note, &flags); ok &= note == 75u && flags == SF_RATCH;
        up_pat_note_get(&r, 16, &note, &flags); ok &= note == 77u && flags == SF_ACCENT;
        up_pat_note_get(&r, 63, &note, &flags); ok &= note == 91u && flags == (SF_RATCH | SF_SLIDE);
        bad += check("note pattern keeps steps 1, 16, 17 and 64", ok);
    }
    bad += check("64-step note category", up_cat_of(&r) == CAT_RENE_WISE && !up_grid(&r));
    ok = 1;
    for (i = 0; i < P_COUNT; i++) ok &= up_value(&r, i) == (int16_t)((int32_t)i - 40);
    bad += check("all instrument values survive compact record", ok);
    bad += check("64-step pattern is not empty", !up_pat_empty(&r));

    n = frame64(a, 9, ENGI_DRUM, "LONG GRID", 1, CAT_FUTURE666);
    bad += check("64-step grid UP_PUT parses", up_parse(a, n, &got, &slot) == 0 &&
                 slot == 9u && up_version(&got) == UP_VER_GRID && up_grid(&got) && up_valid(&got));
    {
        uint8_t hit, acc;
        up_pat_grid_get(&got, 0, &hit, &acc); ok = hit == 0x81u && acc == 0x80u;
        up_pat_grid_get(&got, 15, &hit, &acc); ok &= hit == 0x55u && acc == 0x11u;
        up_pat_grid_get(&got, 16, &hit, &acc); ok &= hit == 0x08u && acc == 0x08u;
        up_pat_grid_get(&got, 63, &hit, &acc); ok &= hit == 0x80u && acc == 0x80u;
        bad += check("base-3 grid packing preserves all eight hits and accents at step 64", ok);
    }
    bad += check("64-step grid category", up_cat_of(&got) == CAT_FUTURE666);

    n = frame16(a, 3, 2, 0, -1);
    bad += check("legacy 16-step note UP_PUT still parses", up_parse(a, n, &r, &slot) == 0 &&
                 up_version(&r) == UP_VER && slot == 3u);
    {
        uint8_t note, flags;
        up_pat_note_get(&r, 15, &note, &flags);
        ok = note == 72u && flags == SF_RATCH;
        up_pat_note_get(&r, 16, &note, &flags); ok &= note == 0u && flags == 0u;
        bad += check("legacy note pattern pads remaining 48 steps with rests", ok);
    }
    n = frame16(a, 4, ENGI_DRUM, 1, CAT_JOHN_AMASTE);
    bad += check("legacy 16-step grid UP_PUT still parses", up_parse(a, n, &r, &slot) == 0 &&
                 up_grid(&r) && up_cat_of(&r) == CAT_JOHN_AMASTE);
    {
        uint8_t hit, acc;
        up_pat_grid_get(&r, 0, &hit, &acc);
        ok = hit == 0x81u && acc == 0x80u;
        up_pat_grid_get(&r, 63, &hit, &acc); ok &= hit == 0u && acc == 0u;
        bad += check("legacy grid pads remaining 48 steps", ok);
    }
    bad += check("short 64-step frame rejected", up_parse(a, n - 2u, &got, &slot) == 1);
    n = frame64(a, 6, 2, "BAD MARKER", 0, CAT_RENE_WISE);
    a[n - 145u] = 0x7Fu;
    bad += check("invalid 64-step marker rejected", up_parse(a, n, &got, &slot) == 1);

    bad += check("new bank fits one storage object", sizeof(up_bank_t) <= ST_PAYLOAD_MAX &&
                 sizeof(up_bank_t) == 3768u);
    memset(up_bank, 0, sizeof up_bank);
    up_bank[1].magic = UP_BANK_MAGIC;
    up_bank[1].rsize = sizeof(up_rec_t);
    up_bank[1].nslot = UP_PER_BANK;
    *up_rec(17) = got;
    bad += check("new bank save", st_save(OBJ_UPRESET0 + 1, &up_bank[1], sizeof up_bank[1]) == 0);
    memset(up_bank, 0, sizeof up_bank);
    len = st_load(OBJ_UPRESET0 + 1, &up_bank[1], sizeof up_bank[1]);
    up_bank_check(1, len);
    bad += check("64-step grid survives flash round trip", up_used(17) && up_grid(up_rec(17)) &&
                 !memcmp(up_rec(17), &got, sizeof got));
    bad += check("other slots remain empty", !up_used(16) && !up_used(18) && !up_used(0));

    /* A real pre-64 bank is migrated in place without losing its parameters,
     * name, category or 16-step content. */
    {
        up_bank_legacy_t old;
        memset(&old, 0, sizeof old);
        old.magic = UP_BANK_MAGIC;
        old.rsize = sizeof(up_rec_legacy_t);
        old.nslot = UP_PER_BANK;
        old.r[0].used = UP_USED; old.r[0].ver = 4u; old.r[0].engine = 2u; old.r[0].np = P_COUNT;
        memcpy(old.r[0].name, "OLD PATCH", 9);
        for (i = 0; i < P_COUNT; i++) old.r[0].packed[i] = (uint8_t)(((int32_t)i - 24) + 64);
        old.r[0].packed[UP_PMAX * 2u - 1u] = CAT_RENE_WISE;
        old.r[0].note[0] = 64u; old.r[0].flags[0] = SF_ACCENT;
        old.r[0].note[15] = 79u; old.r[0].flags[15] = SF_RATCH;
        old.r[1].used = UP_USED; old.r[1].ver = 5u; old.r[1].engine = ENGI_DRUM; old.r[1].np = P_COUNT;
        memcpy(old.r[1].name, "OLD GRID", 8);
        for (i = 0; i < P_COUNT; i++) old.r[1].packed[i] = 64u;
        old.r[1].packed[UP_PMAX * 2u - 1u] = CAT_FUTURE666;
        old.r[1].note[0] = 0x81u; old.r[1].flags[0] = 0x80u;
        memcpy(&up_bank[0], &old, sizeof old);
        up_bank_check(0, sizeof old);
        bad += check("legacy bank migrates to the new record size", up_bank[0].rsize == sizeof(up_rec_t) &&
                     up_used(0) && up_used(1));
        bad += check("legacy note preset keeps name and category", !memcmp(up_rec(0)->name, "OLD PATCH", 9) &&
                     up_cat_of(up_rec(0)) == CAT_RENE_WISE);
        {
            uint8_t note, flags;
            up_pat_note_get(up_rec(0), 0, &note, &flags);
            ok = note == 64u && flags == SF_ACCENT;
            up_pat_note_get(up_rec(0), 15, &note, &flags); ok &= note == 79u && flags == SF_RATCH;
            up_pat_note_get(up_rec(0), 63, &note, &flags); ok &= note == 0u && flags == 0u;
            bad += check("legacy note phrase migrates with 48 empty extension steps", ok);
        }
        {
            uint8_t hit, acc;
            up_pat_grid_get(up_rec(1), 0, &hit, &acc);
            bad += check("legacy 808/909-style grid keeps lane 8 and accent", hit == 0x81u && acc == 0x80u &&
                         up_cat_of(up_rec(1)) == CAT_FUTURE666);
        }
        bad += check("legacy parameter bytes survive migration", up_value(up_rec(0), 10) == -14);
    }

    /* Corrupt grid values outside 3^8 are normalized instead of indexing out of range. */
    {
        up_rec_t badgrid = *up_rec(1);
        memset(badgrid.pattern, 0xFF, sizeof badgrid.pattern);
        up_bank[0].magic = UP_BANK_MAGIC; up_bank[0].rsize = sizeof(up_rec_t); up_bank[0].nslot = UP_PER_BANK;
        *up_rec(1) = badgrid;
        bad += check("corrupt 13-bit grid record saved", st_save(OBJ_UPRESET0, &up_bank[0], sizeof up_bank[0]) == 0);
        memset(up_bank, 0, sizeof up_bank);
        len = st_load(OBJ_UPRESET0, &up_bank[0], sizeof up_bank[0]);
        up_bank_check(0, len);
        {
            uint8_t hit, acc;
            up_pat_grid_get(up_rec(1), 63, &hit, &acc);
            bad += check("corrupt grid is safely normalized on bank load", up_used(1) && !(acc & (uint8_t)~hit));
        }
    }

    printf("\nuser preset tests: %s (%d failures)\n", bad ? "FAIL" : "PASS", bad);
    return bad ? 1 : 0;
}
