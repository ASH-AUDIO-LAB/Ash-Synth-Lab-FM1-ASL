/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* User presets: 32 slots in two storage.c objects (OBJ_UPRESET0/1, A/B sectors at
 * 0xDC000..0xDFFFF), 16 records each, mirrored in RAM so browsing never reads flash.
 * Current record versions 6/7 hold the engine, name, P_COUNT parameters and all 64
 * sequencer steps. A 64-step melodic phrase uses 12 bits per step (7 note + 5 flags);
 * a DRUM grid uses 13 bits per step, a base-3 code for each lane's off / hit / accented
 * hit state. That preserves all eight lane hits and independent accents in 104 bytes.
 *
 * The current record is 235 bytes: four header bytes, 12 name bytes, 114 parameter
 * bytes (P_COUNT in this firmware), 104 pattern bytes and one reserved byte. Sixteen records plus the
 * bank header occupy 3,768 of the 3,840 bytes available to each storage object. The
 * static assertions below deliberately fail if P_COUNT or the record layout grows
 * beyond that budget. The low three bits of ver are the layout version; its high five
 * bits hold the append-only CAT_* category.
 *
 * A 1.0..1.8 bank used 192-byte records and 16-step note/grid patterns. When such a
 * bank is read, it is migrated backwards in the RAM mirror to the 235-byte layout:
 * names, parameter bytes, categories and the original first 16 steps are preserved;
 * steps 17..64 become rests. The flash copy is not rewritten until the next preset
 * save, so a power loss during migration cannot destroy the old bank. Legacy UP_PUT
 * frames are also accepted and padded to 64 steps. FM6's own patch remains beside
 * the user record (up_fm6.c); the record itself contains its engine parameters only.
 *
 * Parameters keep np = the P_COUNT they were stored with; when that differs from
 * today's count, params_by_count maps them by count: the last 8 values are P_E0..P_E7,
 * the first np - 8 are common parameters in order, and missing parameters take their
 * defaults. Common parameters must continue to be added immediately before P_E0;
 * otherwise bump the format and translate. Version 1 (before 1.0) has the same value
 * layout; only PHYS MODEL 2 meant DUST, which up_values loads as MODAL bowed
 * (eng_phys.c phys_legacy). PHYS MODEL 4 (DRUM, legacy versions 2/3) migrates to the
 * DRUM engine (core.h drum_from_phys). SAMPLE SET 4 (PERC, the GM kit, retired after
 * 1.0.2) migrates to DRUM's default kit (core.h drum_from_perc).
 *
 * Legacy note patterns keep TIE and RATCH flags; legacy grid patterns preserve the
 * lane-hit and per-lane accent masks. Old grid versions 3 and 5 both migrate to
 * version 7. A note pattern uses version 6. Version 1 PHYS records that still mean
 * the old MODEL 2 remain marked version 1 so phys_legacy is applied on load.
 * Engine 1 (retired DIGITAL) remains readable: its values are converted to FM6 with
 * the patch kept alongside the record (fm4_convert.c / up_fm6.c).
 *
 * With -DUP_HOST (host test) only the part above #ifndef UP_HOST is built;
 * it needs nothing but core.h. */
#define UP_PER_BANK 16u
#define UP_PMAX 72u                              /* legacy 16-bit value capacity */
#define UP_PARAM_BYTES 114u                      /* P_COUNT in the 1.8 layout */
#define UP_PATTERN_BYTES 104u                    /* 64 x 13-bit grid, or 64 x 12-bit note pattern */
#define UP_USED 0xA5u
#define UP_VER 6u                                /* 64-step note pattern */
#define UP_VER_GRID 7u                           /* 64-step DRUM grid */
#define UP_NP_LEGACY_TAG 0x80u                    /* migrated FM6 records carry their pre-64 tag until upf_boot */
#ifndef ENGI_FM6
#define ENGI_FM6 12u                             /* eng_fm6.c: append-only engine ID, also visible to UP_HOST tests */
#endif
#define UP_BANK_MAGIC 0x31425055u                /* "UPB1" */
typedef struct {
    uint8_t used, ver, engine, np;               /* ver low 3 bits = layout; high 5 bits = CAT_* */
    char name[12];                               /* ASCII 32..126, 0-padded (no 0 when 12 long) */
    uint8_t packed[UP_PARAM_BYTES];              /* value + 64, in P_* order */
    uint8_t pattern[UP_PATTERN_BYTES];           /* 64 x 12-bit notes, or 64 x 13-bit base-3 drum steps */
    uint8_t reserved;                            /* kept zero; fixed-size record alignment/version room */
} up_rec_t;
typedef struct {
    uint32_t magic;
    uint16_t rsize, nslot;
    up_rec_t r[UP_PER_BANK];
} up_bank_t;
/* Frozen 1.0..1.8 bank layout. A bank is migrated in-place, from its last
 * record backwards, so a larger destination record never overwrites a source
 * record which has not yet been copied. */
typedef struct {
    uint8_t used, ver, engine, np;
    char name[12];
    union { int16_t p[UP_PMAX]; uint8_t packed[UP_PMAX * 2u]; };
    uint8_t note[16], flags[16];
} up_rec_legacy_t;
typedef struct {
    uint32_t magic;
    uint16_t rsize, nslot;
    up_rec_legacy_t r[UP_PER_BANK];
} up_bank_legacy_t;
_Static_assert(sizeof(up_rec_legacy_t) == 192u, "legacy user preset record layout");
_Static_assert(sizeof(up_rec_t) == 235u, "64-step user preset record layout");
_Static_assert(sizeof(up_bank_legacy_t) == 3080u, "legacy user preset bank layout");
_Static_assert(sizeof(up_bank_t) == 3768u && sizeof(up_bank_t) <= 3840u, "64-step user preset bank fits one storage object");
_Static_assert(P_COUNT <= UP_PARAM_BYTES && P_COUNT < 128, "user preset record: P_COUNT");
static up_bank_t up_bank[UP_SLOTS / UP_PER_BANK] __attribute__((section(".pool")));   /* (main loop only) */

static up_rec_t *up_rec(uint32_t k) { return &up_bank[k / UP_PER_BANK].r[k % UP_PER_BANK]; }

#include "category.c"
static uint32_t up_version(const up_rec_t *r) { return r->ver & 7u; }
static uint32_t up_np(const up_rec_t *r) { return r->np & 127u; }
static uint32_t up_cat_of(const up_rec_t *r)
{
    uint32_t c = r->ver >> 3;
    /* CAT_NONE (zero) is deliberately not a stored category: legacy records without one
     * inherit the engine's natural category, e.g. a migrated DRUM kit remains DRUM. */
    return c && c < CAT_N ? c : cat_of_engine(r->engine);
}
static void up_set_cat(up_rec_t *r, uint32_t c)
{
    if (c < CAT_N)
        r->ver = (uint8_t)((r->ver & 7u) | (c << 3));
}
static int up_grid(const up_rec_t *r) { return up_version(r) == UP_VER_GRID; }
static int up_valid(const up_rec_t *r)
{
    uint32_t ver = up_version(r), i, cat = r->ver >> 3, np = up_np(r);
    if (!(r->used == UP_USED && (ver == UP_VER || ver == UP_VER_GRID ||
          (ver == 1u && r->engine == ENGI_PHYS)) && r->engine < NENGINES &&
          np >= 8u && np <= UP_PARAM_BYTES && r->name[0] && cat < CAT_N))
        return 0;
    if ((r->np & UP_NP_LEGACY_TAG) && (r->engine != ENGI_FM6 || (ver != UP_VER && ver != UP_VER_GRID)))
        return 0;
    for (i = 0; i < np; i++)
        if (r->packed[i] > 191u)
            return 0;
    return 1;
}
static int up_used(uint32_t k) { return k < UP_SLOTS && up_valid(up_rec(k)); }
static int16_t up_value(const up_rec_t *r, uint32_t k) { return (int16_t)r->packed[k] - 64; }
static void up_set_value(up_rec_t *r, uint32_t k, int16_t v) { r->packed[k] = (uint8_t)(v + 64); }

/* Little-endian bit fields; used only when a preset is saved, loaded or sent. */
static void up_bits_put(uint8_t *dst, uint32_t bit, uint32_t width, uint32_t value)
{
    uint32_t i;
    for (i = 0; i < width; i++) {
        uint8_t mask = (uint8_t)(1u << ((bit + i) & 7u));
        if ((value >> i) & 1u)
            dst[(bit + i) >> 3] |= mask;
        else
            dst[(bit + i) >> 3] &= (uint8_t)~mask;
    }
}
static uint32_t up_bits_get(const uint8_t *src, uint32_t bit, uint32_t width)
{
    uint32_t i, value = 0;
    for (i = 0; i < width; i++)
        value |= (uint32_t)((src[(bit + i) >> 3] >> ((bit + i) & 7u)) & 1u) << i;
    return value;
}
static void up_pat_norm(uint8_t *note, uint8_t *flags)   /* tie: no note; rest: no flags */
{
    *note &= 127u;
    if (*flags & 4u) {
        *note = 0;
        *flags = 4;
    } else {
        *flags = *note ? (uint8_t)(*flags & (SF_ACCENT | SF_SLIDE | SF_RATCH)) : 0u;
    }
}
static void up_pat_note_set(up_rec_t *r, uint32_t i, uint8_t note, uint8_t flags)
{
    if ((r->np & UP_NP_LEGACY_TAG) && i >= 16u) return;
    up_pat_norm(&note, &flags);
    up_bits_put(r->pattern, i * 12u, 12u, (uint32_t)note | (uint32_t)(flags & 31u) << 7);
}
static void up_pat_note_get(const up_rec_t *r, uint32_t i, uint8_t *note, uint8_t *flags)
{
    uint32_t v;
    if ((r->np & UP_NP_LEGACY_TAG) && i >= 16u) { *note = *flags = 0; return; }
    v = up_bits_get(r->pattern, i * 12u, 12u);
    *note = (uint8_t)(v & 127u);
    *flags = (uint8_t)(v >> 7);
    up_pat_norm(note, flags);
}
/* Each of 8 drum lanes has three states (off, hit, accented hit): 3^8 = 6561,
 * so all hits and per-lane accents fit exactly in 13 bits per step. */
static void up_pat_grid_set(up_rec_t *r, uint32_t i, uint8_t hit, uint8_t acc)
{
    uint32_t l, code = 0, mul = 1;
    if ((r->np & UP_NP_LEGACY_TAG) && i >= 16u) return;
    acc &= hit;
    for (l = 0; l < 8u; l++) {
        uint32_t bit = 1u << l, digit = !(hit & bit) ? 0u : (acc & bit) ? 2u : 1u;
        code += digit * mul;
        mul *= 3u;
    }
    up_bits_put(r->pattern, i * 13u, 13u, code);
}
static void up_pat_grid_get(const up_rec_t *r, uint32_t i, uint8_t *hit, uint8_t *acc)
{
    uint32_t l, code;
    if ((r->np & UP_NP_LEGACY_TAG) && i >= 16u) { *hit = *acc = 0; return; }
    code = up_bits_get(r->pattern, i * 13u, 13u);
    *hit = *acc = 0;
    for (l = 0; l < 8u; l++) {
        uint32_t digit = code % 3u, bit = 1u << l;
        code /= 3u;
        if (digit) *hit |= (uint8_t)bit;
        if (digit == 2u) *acc |= (uint8_t)bit;
    }
}
static void up_pat_wire(const up_rec_t *r, uint32_t i, uint8_t *a, uint8_t *b, uint8_t *hi)
{
    uint8_t x, y;
    if (up_grid(r)) {
        up_pat_grid_get(r, i, &x, &y);
        *a = x & 127u; *b = y & 127u;
        *hi = (uint8_t)((x >> 7) | ((y >> 7) << 1));
    } else {
        up_pat_note_get(r, i, &x, &y);
        *a = x; *b = y; *hi = 0;
    }
}
static void up_migrate(up_rec_t *r)
{
    int16_t e[8]; uint32_t k;
    if (!up_valid(r)) return;
    for (k = 0; k < 8u; k++) e[k] = up_value(r, up_np(r) - 8u + k);
    if (drum_from_phys(r->engine, e) || drum_from_perc(r->engine, e)) {
        r->engine = ENGI_DRUM;
        for (k = 0; k < 8u; k++) up_set_value(r, up_np(r) - 8u + k, e[k]);
        if (up_version(r) == 1u)
            r->ver = (uint8_t)((r->ver & 0xF8u) | UP_VER);
    }
}
static int up_legacy_valid(const up_rec_legacy_t *r)
{
    uint32_t i;
    if (!(r->used == UP_USED && r->ver >= 1u && r->ver <= 5u && r->engine < NENGINES &&
          r->np >= 8u && r->np <= (r->ver >= 4u ? UP_PMAX * 2u : UP_PMAX) && r->name[0]))
        return 0;
    if (r->ver >= 4u) {
        for (i = 0; i < r->np; i++) if (r->packed[i] > 191u) return 0;
    } else {
        for (i = 0; i < r->np; i++) if (r->p[i] < -64 || r->p[i] > 127) return 0;
    }
    return 1;
}
static int16_t up_legacy_value(const up_rec_legacy_t *r, uint32_t i)
{
    return r->ver >= 4u ? (int16_t)r->packed[i] - 64 : r->p[i];
}
static uint32_t up_legacy_tag(const up_rec_legacy_t *r)
{
    const uint8_t *b = (const uint8_t *)r;
    uint32_t i, h = 2166136261u;
    for (i = 0; i < sizeof *r; i++)
        if (i < 4u || i >= 16u)
            h = (h ^ b[i]) * 16777619u;
    return h;
}
static void up_legacy_to_new(const up_rec_legacy_t *src, up_rec_t *dst)
{
    uint32_t i, grid;
    memset(dst, 0, sizeof *dst);
    if (!up_legacy_valid(src) || src->np > UP_PARAM_BYTES)
        return;
    dst->used = UP_USED;
    dst->engine = src->engine;
    dst->np = (uint8_t)(src->np | (src->engine == ENGI_FM6 ? UP_NP_LEGACY_TAG : 0u));
    memcpy(dst->name, src->name, sizeof dst->name);
    for (i = 0; i < src->np; i++)
        up_set_value(dst, i, up_legacy_value(src, i));
    if (src->ver >= 4u && src->np <= UP_PMAX * 2u - 1u && src->packed[UP_PMAX * 2u - 1u] < CAT_N)
        up_set_cat(dst, src->packed[UP_PMAX * 2u - 1u]);
    grid = src->ver == 3u || src->ver == 5u;
    dst->ver = (uint8_t)((dst->ver & 0xF8u) | (grid ? UP_VER_GRID :
                    (src->ver == 1u && src->engine == ENGI_PHYS ? 1u : UP_VER)));
    for (i = 0; i < 16u; i++) {
        if (grid)
            up_pat_grid_set(dst, i, src->note[i], src->flags[i]);
        else
            up_pat_note_set(dst, i, src->note[i], src->flags[i]);
    }
    if (src->engine == ENGI_FM6) {
        uint32_t tag = up_legacy_tag(src);
        dst->pattern[100] = (uint8_t)tag;
        dst->pattern[101] = (uint8_t)(tag >> 8);
        dst->pattern[102] = (uint8_t)(tag >> 16);
        dst->pattern[103] = (uint8_t)(tag >> 24);
    }
    up_migrate(dst);
}
static void up_bank_check(uint32_t b, int len)
{
    up_bank_t *bk = &up_bank[b];
    uint32_t i, k;
    if (len == (int)sizeof(up_bank_legacy_t)) {
        up_bank_legacy_t *old = (up_bank_legacy_t *)bk;
        if (old->magic != UP_BANK_MAGIC || old->rsize != sizeof(up_rec_legacy_t) || old->nslot != UP_PER_BANK) {
            memset(bk, 0, sizeof *bk);
            return;
        }
        /* Copy backwards: each new record is larger, and may overlap only old
         * records with a higher index which have already been migrated. */
        for (i = UP_PER_BANK; i-- > 0u;) {
            up_rec_legacy_t source = old->r[i];
            up_legacy_to_new(&source, &bk->r[i]);
        }
        bk->magic = UP_BANK_MAGIC;
        bk->rsize = sizeof(up_rec_t);
        bk->nslot = UP_PER_BANK;
    } else if (len != (int)sizeof *bk || bk->magic != UP_BANK_MAGIC ||
               bk->rsize != sizeof(up_rec_t) || bk->nslot != UP_PER_BANK) {
        memset(bk, 0, sizeof *bk);
        return;
    }
    for (i = 0; i < UP_PER_BANK; i++) {
        up_rec_t *r = &bk->r[i];
        if (!up_valid(r)) {
            memset(r, 0, sizeof *r);
            continue;
        }
        up_migrate(r);
        if (up_grid(r)) {
            for (k = 0; k < 64u; k++) {
                uint8_t hit, acc;
                up_pat_grid_get(r, k, &hit, &acc);
                up_pat_grid_set(r, k, hit, acc & hit);
            }
        } else {
            for (k = 0; k < 64u; k++) {
                uint8_t note, flags;
                up_pat_note_get(r, k, &note, &flags);
                up_pat_note_set(r, k, note, flags);
            }
        }
    }
}

static void up_params(const up_rec_t *r, int16_t *out, const int16_t *def)
{
    int16_t values[UP_PMAX * 2u];
    for (uint32_t i = 0; i < up_np(r) && i < NELEM(values); i++) values[i] = up_value(r, i);
    params_by_count(out, values, up_np(r), def);
}

static int up_name_ok(const uint8_t *s, uint32_t n)   /* 1..12 printable ASCII */
{
    uint32_t i;
    if (!n || n > 12u)
        return 0;
    for (i = 0; i < n; i++)
        if (s[i] < 32u || s[i] > 126u)
            return 0;
    return 1;
}

static void up_name(uint32_t k, char *b)       /* upper case, 0-terminated: b holds 13 */
{
    const up_rec_t *r = up_rec(k);
    uint32_t i;
    for (i = 0; i < 12u && r->name[i]; i++)
        b[i] = r->name[i] >= 'a' && r->name[i] <= 'z' ? (char)(r->name[i] - 32) : r->name[i];
    b[i] = 0;
}

#ifndef UP_HOST
static void up_pat_from(up_rec_t *r, const step_t *st, int grid)
{
    uint32_t i;
    r->np &= 127u;                         /* a fresh full 64-step pattern replaces any legacy tag trailer */
    memset(r->pattern, 0, sizeof r->pattern);
    r->ver = (uint8_t)((r->ver & 0xF8u) | (grid ? UP_VER_GRID : UP_VER));
    for (i = 0; i < 64u; i++) {
        if (grid)
            up_pat_grid_set(r, i, (uint8_t)step_lanes(&st[i]), (uint8_t)step_accents(&st[i]));
        else {
            uint8_t note = st[i].time == ST_NOTE && st[i].n ? st[i].note[0] : 0u;
            uint8_t flags = st[i].time == ST_TIE ? 4u :
                            (uint8_t)(note ? st[i].flags & (SF_ACCENT | SF_SLIDE | SF_RATCH) : 0u);
            up_pat_note_set(r, i, note, flags);
        }
    }
}
#endif
static int up_pat_empty(const up_rec_t *r)
{
    uint32_t i;
    for (i = 0; i < 64u; i++) {
        if (up_grid(r)) {
            uint8_t hit, acc;
            up_pat_grid_get(r, i, &hit, &acc);
            if (hit) return 0;
        } else {
            uint8_t note, flags;
            up_pat_note_get(r, i, &note, &flags);
            if (note) return 0;
        }
    }
    return 1;
}

/* UP_PUT accepts the legacy 16-step frame, or the extended 64-step frame:
 * 16 low pairs, kind, 16 high bytes, category, marker 64, 48 low pairs, 48 high bytes.
 * The wire stays simple; the flash record stores a compact 12/13-bit representation. */
static int up_parse(const uint8_t *a, uint32_t na, up_rec_t *r, uint32_t *slot)
{
    uint32_t i, n, k, end, kind = 0, cat = 0, extended = 0;
    if (na < 3u)
        return 1;
    *slot = a[0];
    for (n = 0; 2u + n < na && a[2 + n]; n++)
        ;
    k = 3u + n;
    end = k + 2u * P_COUNT + 32u;
    if (a[0] >= UP_SLOTS || a[1] >= NENGINES || 2u + n >= na || !up_name_ok(a + 2, n))
        return 1;
    if (na == end + 163u) {
        if (a[end] > 1u || a[end + 17u] >= CAT_N || a[end + 18u] != 64u)
            return 1;
        kind = a[end]; cat = a[end + 17u]; extended = 1;
    } else if (na == end + 17u || na == end + 18u) {
        if (a[end] > 1u || (na == end + 18u && a[end + 17u] >= CAT_N))
            return 1;
        kind = a[end];
        if (na == end + 18u) cat = a[end + 17u];
    } else if (na != end) {
        return 1;
    }
    up_rec_t staged, *target = r;
    r = &staged;
    memset(r, 0, sizeof *r);
    r->used = UP_USED;
    r->ver = kind ? UP_VER_GRID : UP_VER;
    r->engine = a[1];
    r->np = P_COUNT;
    for (i = 0; i < n; i++)
        r->name[i] = (char)a[2 + i];
    for (i = 0; i < P_COUNT; i++, k += 2u) {
        int32_t value = (int32_t)((a[k] & 127u) | (a[k + 1] & 127u) << 7) - 8192;
        if (value < -64 || value > 127) return 1;
        up_set_value(r, i, (int16_t)value);
    }
    if (kind) {
        for (i = 0; i < 16u; i++) {
            uint32_t hi = na == end ? 0u : a[end + 1u + i];
            uint8_t hit = (uint8_t)((a[k + 2u * i] & 127u) | (hi & 1u) << 7);
            uint8_t acc = (uint8_t)(((a[k + 2u * i + 1u] & 127u) | (hi & 2u) << 6) & hit);
            up_pat_grid_set(r, i, hit, acc);
        }
    } else {
        for (i = 0; i < 16u; i++)
            up_pat_note_set(r, i, a[k + 2u * i], a[k + 2u * i + 1u]);
    }
    if (extended) {
        uint32_t p = end + 19u;
        for (i = 16u; i < 64u; i++, p += 2u) {
            if (kind) {
                uint32_t hi = a[end + 115u + i - 16u];
                uint8_t hit = (uint8_t)((a[p] & 127u) | (hi & 1u) << 7);
                uint8_t acc = (uint8_t)(((a[p + 1u] & 127u) | (hi & 2u) << 6) & hit);
                up_pat_grid_set(r, i, hit, acc);
            } else {
                up_pat_note_set(r, i, a[p], a[p + 1u]);
            }
        }
    }
    up_set_cat(r, cat);
    up_migrate(r);
    *target = *r;
    return 0;
}

#ifndef UP_HOST
static void up_values(const up_rec_t *r, int16_t *v)   /* mapped and clamped for its engine */
{
    int16_t def[P_COUNT];
    uint32_t i;
    for (i = 0; i < P_COUNT; i++)
        def[i] = param_desc_of(r->engine, i)->def;
    up_params(r, v, def);
    if (up_version(r) == 1u && ENGINES[r->engine] == &ENG_PHYS)   /* (before 1.0: MODEL 2 was DUST) */
        phys_legacy(&v[P_E0]);
    for (i = 0; i < P_COUNT; i++)
        v[i] = (int16_t)param_fit(param_desc_of(r->engine, i), v[i]);   /* (a retired KIT: the kit it plays) */
}

#include "up_fm6.c"                            /* the FM6 user presets' patches: the same kind of store */
#include "fm6_vbank.c"                         /* FM6's voice bank (SLOT B1..B32, 1.4.1) */

static void up_boot(void)                      /* persist_boot: the banks from flash */
{
#if FELUCCA_FLASH
    uint32_t b;
    for (b = 0; b < UP_SLOTS / UP_PER_BANK; b++)
        up_bank_check(b, flash_ok ? st_load(OBJ_UPRESET0 + b, &up_bank[b], sizeof up_bank[b]) : -1);
#endif
    upf_boot();                                  /* (after the banks: it may move the retired FM6 bank's patches) */
    fvb_boot();                                  /* FM6's voice bank: a staged one finished, its voices */
#ifdef FELUCCA_FAVORITES
    for (uint32_t k = 0; k < UP_SLOTS; k++)
        if (!up_used(k)) favorite_set(NENGINES, k, 0);
#endif
}

/* record k = *r (0: erase), then the bank to flash: 0 ok, 1 bad slot, 2 flash error or the transport runs (nothing
 * written), 3 no flash (kept in RAM) */
static int up_put(uint32_t k, const up_rec_t *r)
{
    up_bank_t *bk;
#if FELUCCA_FLASH
    up_rec_t old;
    uint32_t magic;
    uint16_t rsize, nslot;
#endif
    if (k >= UP_SLOTS)
        return 1;
    if (transport_busy()) {                            /* no flash erase while playing (project_save) */
        ui_message("STOP TO SAVE");
        return 2;
    }
    bk = &up_bank[k / UP_PER_BANK];
#if FELUCCA_FLASH
    old = *up_rec(k);
    magic = bk->magic;
    rsize = bk->rsize;
    nslot = bk->nslot;
#endif
    bk->magic = UP_BANK_MAGIC;
    bk->rsize = sizeof(up_rec_t);
    bk->nslot = UP_PER_BANK;
    if (r)
        *up_rec(k) = *r;
    else
        memset(up_rec(k), 0, sizeof(up_rec_t));
#if FELUCCA_FLASH
    if (flash_ok && st_save(OBJ_UPRESET0 + k / UP_PER_BANK, bk, sizeof *bk)) {
        *up_rec(k) = old;
        bk->magic = magic;
        bk->rsize = rsize;
        bk->nslot = nslot;
        return 2;
    }
#endif
    if (!r) {
#ifdef FELUCCA_FAVORITES
        if (favorite_set(NENGINES, k, 0)) settings_save();
#endif
        uint32_t i;
        for (i = 0; i < NTRK; i++)
            if (trk[i].user == k + 1u)
                trk[i].user = 0;
    }
    up_gen++;
#if FELUCCA_FLASH
    if (flash_ok)
        return 0;
#endif
    return 3;
}

static void up_slot_label(char *b, uint32_t k)  /* "U07" */
{
    b[0] = 'U';
    b[1] = (char)('0' + (k + 1u) / 10u);
    b[2] = (char)('0' + (k + 1u) % 10u);
    b[3] = 0;
}

/* the automatic name of engine e's sound in slot k: engine name + slot number ("ANALOG 07"); b holds 13 */
static void up_auto_name(char *b, uint32_t e, uint32_t k)
{
    char l[4];
    e %= NENGINES;
    str_cpy(b, ENGINES[eng_ok(e) ? e : ENGI_FM6]->name, 9);   /* (a DIGITAL record plays as FM6) */
    up_slot_label(l, k);
    str_cpy(b + str_len(b), " ", 2);
    str_cpy(b + str_len(b), l + 1, 3);
}

/* the record's name = name (at most 12), 0 or "": the automatic one */
static void up_set_name(up_rec_t *r, uint32_t k, const char *name)
{
    char b[16];
    uint32_t i;
    if (!name || !name[0]) {
        up_auto_name(b, r->engine, k);
        name = b;
    }
    memset(r->name, 0, sizeof r->name);
    for (i = 0; i < 12u && name[i]; i++)
        r->name[i] = name[i];
}

static uint32_t up_cat(uint32_t k) { return up_cat_of(up_rec(k % UP_SLOTS)); }   /* a used slot's category */
static uint32_t track_cat(const track_t *t);     /* (ui.c: the category of the sound a track plays) */

/* the selected part's sound -> slot k; name 0 or "": the automatic name (up_auto_name); cat its category (CAT_*), 0:
 * the one of the sound it came from (track_cat); up_put's result */
static int up_store_cat(uint32_t k, const char *name, uint32_t cat)
{
    up_rec_t r;
    uint32_t i;
    memset(&r, 0, sizeof r);
    r.used = UP_USED;
    r.ver = UP_VER;
    r.engine = TSEL->eng_req;
    r.np = P_COUNT;
    up_set_name(&r, k, name);
    for (i = 0; i < P_COUNT; i++)
        up_set_value(&r, i, motion_base_value(TSEL, i));
    up_pat_from(&r, TSEL->step, drum_track(TSEL));
    up_set_cat(&r, cat ? cat : track_cat(TSEL));
    {
        int rc = up_put(k, &r);                         /* the record first, then its FM6 patch (up_fm6.c) */
        if ((rc == 0 || rc == 3) && r.engine == ENGI_FM6) {
            int u = upf_store(k, (uint32_t)(TSEL - trk));
            if (u == 2)
                rc = 2;
        }
        return rc;
    }
}

static int up_store(uint32_t k, const char *name) { return up_store_cat(k, name, 0); }

/* slot k renamed (name 0 or "": the automatic one) and given category cat (0: kept), the sound and its pattern as
 * they are; up_put's result, 1 for an empty slot */
static int up_rename_cat(uint32_t k, const char *name, uint32_t cat)
{
    up_rec_t r;
    if (!up_used(k))
        return 1;
    r = *up_rec(k);
    up_set_name(&r, k, name);
    if (cat)                                      /* 0 means preserve the existing category */
        up_set_cat(&r, cat);
    return up_put(k, &r);
}
static int up_rename(uint32_t k, const char *name) { return up_rename_cat(k, name, 0); }

/* slot k -> the selected part's sound: engine and every parameter except the track's own (param_kept:
 * the mix, ARP, SCL, the pattern parameters, the SLICER). The steps stay: the record's pattern is
 * loaded only from SAVE > PHRASES (up_pat_load). 0 ok, 1 empty */
static int up_load(uint32_t k)
{
    const up_rec_t *r;
    int16_t v[P_COUNT];
    uint32_t i;
    track_t *t = TSEL;
    if (!up_used(k))
        return 1;
    r = up_rec(k);
    up_values(r, v);
    load_begin(t, UNDO_SOUND);                          /* (ui.c: the copy for SAVE held = undo) */
    panic_req |= (uint8_t)(1u << song.sel);
#if !FELUCCA_FM4
    if (r->engine == ENGI_DIGITAL) {                    /* a DIGITAL sound (kept as it was stored): FM6 */
        int16_t p[P_COUNT];
        for (i = 0; i < P_COUNT; i++)
            p[i] = param_kept(i) ? t->p[i] : v[i];
        fm4_apply(t, p);
    } else
#endif
    {
        fm1_irq_off();                                  /* the audio ISR must not see half a sound */
        t->eng_req = r->engine;
        for (i = 0; i < P_COUNT; i++)
            if (!param_kept(i))
                t->p[i] = v[i];
        t->preset = 0;
        fm1_irq_on();
        upf_track_load(t, k);                           /* FM6: the preset's own patch (up_fm6.c) */
    }
    t->user = (uint8_t)(k + 1u);
    load_end(t);
    sync_reload = 1;
    ui.force = 1;
    return 0;
}

/* the patterns of the user presets (SAVE > PHRASES lists them after the factory ones, ui.c pat_count) */
static int up_has_pat(uint32_t k) { return up_used(k) && !up_pat_empty(up_rec(k)); }

static uint32_t up_pat_count(void)
{
    uint32_t k, n = 0;
    for (k = 0; k < UP_SLOTS; k++)
        n += (uint32_t)up_has_pat(k);
    return n;
}

static uint32_t up_pat_nth(uint32_t n)         /* slot of the n-th one that holds a pattern (n < up_pat_count()) */
{
    uint32_t k;
    for (k = 0; k < UP_SLOTS; k++)
        if (up_has_pat(k) && !n--)
            return k;
    return 0;
}

static uint32_t up_pat_rank(uint32_t slot)     /* ones that hold a pattern before it */
{
    uint32_t k, n = 0;
    for (k = 0; k < slot && k < UP_SLOTS; k++)
        n += (uint32_t)up_has_pat(k);
    return n;
}

/* slot k's pattern -> track t's steps 1..64 (the rest cleared), with the record's LEN (1..64), DIV,
 * SWING and GATE; the sound stays (ui.c pat_load: the undo copy) */
static void up_pat_load(track_t *t, uint32_t k)
{
    const up_rec_t *r;
    int16_t v[P_COUNT];
    uint32_t i;
    if (!up_has_pat(k))
        return;
    r = up_rec(k);
    up_values(r, v);
    for (i = 0; i < 64u; i++) {
        step_t *st = &t->step[i];
        step_clear(st);
        if (up_grid(r)) {
            uint8_t hit, acc;
            up_pat_grid_get(r, i, &hit, &acc);
            if (hit) {
                st->time = ST_NOTE;
                st->hit = hit;
                st->acc = acc & hit;
                st->vel = 96u;
            }
        } else {
            uint8_t note, flags;
            up_pat_note_get(r, i, &note, &flags);
            if (flags & 4u) {
                st->time = ST_TIE;
                st->flags = 4u;
            } else if (note) {
                st->time = ST_NOTE;
                st->n = 1u;
                st->note[0] = note;
                st->flags = flags & (SF_ACCENT | SF_SLIDE | SF_RATCH);
                st->vel = 96u;
            }
        }
    }
    for (i = P_SDIV; i <= P_SGATE; i++)
        t->p[i] = v[i];
    t->p[P_SLEN] = (int16_t)clamp(v[P_SLEN], 1, 64);
}

/* the engine a used slot's sound plays on (a DIGITAL record: FM6, without FELUCCA_FM4) */
static uint32_t up_engine(uint32_t k) { return eng_ok(up_rec(k)->engine) ? up_rec(k)->engine : ENGI_FM6; }

static uint32_t up_count(void)                 /* used slots */
{
    uint32_t k, n = 0;
    for (k = 0; k < UP_SLOTS; k++)
        n += (uint32_t)up_used(k);
    return n;
}

static uint32_t up_nth(uint32_t n)             /* slot of the n-th used one (n < up_count()) */
{
    uint32_t k;
    for (k = 0; k < UP_SLOTS; k++)
        if (up_used(k) && !n--)
            return k;
    return 0;
}

static uint32_t up_rank(uint32_t slot)         /* used slots before it */
{
    uint32_t k, n = 0;
    for (k = 0; k < slot && k < UP_SLOTS; k++)
        n += (uint32_t)up_used(k);
    return n;
}

/* SAVE > USER page actions, with the message in the top bar. name: the save's or the rename's (0 or "": automatic);
 * cat: its category (0: the sound's, a rename keeps it) */
static void up_ui_named(uint32_t op, uint32_t k, const char *name, uint32_t cat)   /* 0 load, 1 erase, 2 save, 3 rename */
{
    char l[4];
    int rc;
    up_slot_label(l, k);
    if ((op < 2u || op == 3u) && !up_used(k)) {
        ui_message("EMPTY SLOT");
        return;
    }
    if (op && (song.playing || chain_busy() || transport_req == 1u)) {    /* (up_put refuses too) */
        ui_message("STOP TO SAVE");
        return;
    }
    if (op == 0u) {
        up_load(k);
        if (up_has_pat(k))                              /* SAVE > PHRASES starts at its pattern */
            ui.ppick = (uint8_t)(NPATTERNS + up_pat_rank(k));
        ui_say("LOADED ", l);
        return;
    }
    rc = op == 1u ? up_put(k, 0) : op == 3u ? up_rename_cat(k, name, cat) : up_store_cat(k, name, cat);
    if (rc == 3)
        ui_message(op == 1u ? "ERASED (RAM)" : op == 3u ? "RENAMED (RAM)" : "SAVED (RAM)");
    else if (rc)
        ui_message(op == 1u ? "ERASE ERROR" : "SAVE ERROR");
    else
        ui_say(op == 1u ? "ERASED " : op == 3u ? "RENAMED " : "SAVED ", l);
    ui.force = 1;
}
static void up_ui(uint32_t op, uint32_t k) { up_ui_named(op, k, 0, 0); }
#endif
