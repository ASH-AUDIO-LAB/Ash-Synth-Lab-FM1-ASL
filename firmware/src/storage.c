/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Persistent storage on the SPI NOR.
 *
 * Every object has an A/B sector pair. A save goes to the copy that is not
 * the current one: erase the sector, program the payload pages (from offset
 * 256), then the 32-byte header at offset 0 LAST. The header is the commit
 * record (magic, seq, length, payload CRC, header CRC); on load the valid
 * copy with the newest seq wins (including wrap), so a write torn at any point leaves the
 * previous copy in charge.
 *
 * Flash access goes through three hooks (also used by the host test):
 *   st_read(off, dst, n)   st_erase(off)   st_prog(off, src, n)
 */
#define ST_MAGIC 0x554C4546u                   /* "FELU" */
#include "storage_layout.h"

/* flash map (FL_DATA 0x97000..0xDFFFF, FL_GLOB 0xFC000.., FL_AUTO 0xE5000..0xE6FFF, FL_VBANK 0xE7000): settings 0xFC000, projects
 * 0x97000..0x9EFFF (first A/B sectors; expanded project payloads use 0xE8000..0xF7FFF), user sample slots 0xA0000..0xDBFFF
 * (eng_sample.c), user preset banks 0xDC000..0xDFFFF (upreset.c),
 * the user presets' FM6 patches (up_fm6.c, since 1.0.3): copy A 0x9F000, copy B 0xFE000; the autosave (project.c,
 * 1.2): A 0xE5000, B 0xE6000, above the OTA staging (0xE0000..0xE4FFF), in the margin the stock firmware's own update
 * stages into (only ever while the stock firmware runs: a later Felucca finds no valid copy and starts as without one).
 * Those two sectors held the FM6 patch bank of 1.0..1.0.2 (OBJ_FM6BANK, retired): both objects use the same pair,
 * told apart by the commit record's type. The bank is only read, once, to move its patches into the user presets
 * (up_fm6.c upf_boot); the first write of the new object goes to the sector that does not hold the bank's newest
 * copy (st_save_to), so a power cut never loses both.
 * Expanded projects reserve 16 sectors at 0xE8000..0xF7FFF; 0xF8000..0xFBFFF remains reserved. The FM6 voice bank
 * (1.4.1, fm6_vbank.c): 0xE7000, the sector above the autosave, with a commit record of the same
 * kind (type OBJ_FM6VB, not an st_load object); a new bank is first staged in the autosave's older copy (fm6_vbank.c). */
enum { OBJ_SETTINGS, OBJ_PROJECT0, OBJ_UPRESET0 = OBJ_PROJECT0 + 4, OBJ_FM6BANK = OBJ_UPRESET0 + 2, OBJ_UPFM6,
       OBJ_AUTOSAVE, OBJ_COUNT };
#define OBJ_FM6VB 32u                          /* the voice bank's commit records (fm6_vbank.c; >= OBJ_COUNT: st_load
                                                * never takes one, no object here takes its sectors) */

typedef struct {
    uint32_t magic;
    uint16_t type, slot;
    uint32_t seq, len, crc, rsv[2];
    uint32_t hcrc;
} st_hdr_t;
_Static_assert(sizeof(st_hdr_t) == 32u, "storage commit record layout");

static int st_read(uint32_t off, void *dst, uint32_t n);
static int st_erase(uint32_t off);
static int st_prog(uint32_t off, const void *src, uint32_t n);

static uint32_t st_crc32_add(uint32_t c, const void *p, uint32_t n)   /* zlib CRC-32, 4 bits per step; running:
                                                                         * from 0xFFFFFFFF, the CRC is ~c */
{
    static const uint32_t T[16] = {
        0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
        0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu};
    const uint8_t *b = p;
    while (n--) {
        c ^= *b++;
        c = (c >> 4) ^ T[c & 15u];
        c = (c >> 4) ^ T[c & 15u];
    }
    return c;
}
static uint32_t st_crc32(const void *p, uint32_t n) { return ~st_crc32_add(0xFFFFFFFFu, p, n); }

static uint32_t st_sector(uint32_t obj, uint32_t copy)  /* flash offset of copy A (0) / B (1) */
{
    if (obj == OBJ_SETTINGS)
        return 0xFC000u + copy * ST_SECTOR;
    if (obj == OBJ_FM6BANK || obj == OBJ_UPFM6)          /* (the same pair: see the flash map) */
        return copy ? 0xFE000u : 0x9F000u;
    if (obj == OBJ_AUTOSAVE)
        return 0xE5000u + copy * ST_SECTOR;
    if (obj >= OBJ_UPRESET0)
        return 0xDC000u + (obj - OBJ_UPRESET0) * 2u * ST_SECTOR + copy * ST_SECTOR;
    return 0x97000u + (obj - OBJ_PROJECT0) * 2u * ST_SECTOR + copy * ST_SECTOR;
}

static uint8_t st_buf[ST_BUFFER_MAX] __attribute__((aligned(4), section(".pool")));   /* (main loop only) */

static int st_project(uint32_t obj) { return obj >= OBJ_PROJECT0 && obj < OBJ_UPRESET0; }
#define ST_AUTOSAVE_EXT_BASE 0xF8000u
static int st_extended(uint32_t obj) { return st_project(obj) || obj == OBJ_AUTOSAVE; }
static uint32_t st_capacity(uint32_t obj) { return st_extended(obj) ? ST_PROJECT_PAYLOAD_MAX : ST_PAYLOAD_MAX; }
static uint32_t st_project_ext_sector(uint32_t obj, uint32_t copy, uint32_t part)
{
    return ST_PROJECT_EXT_BASE + (obj - OBJ_PROJECT0) * ST_PROJECT_EXT_SECTORS * ST_SECTOR +
           copy * 2u * ST_SECTOR + (part - 1u) * ST_SECTOR;
}
static uint32_t st_ext_sector(uint32_t obj, uint32_t copy, uint32_t part)
{
    return st_project(obj) ? st_project_ext_sector(obj, copy, part) :
           ST_AUTOSAVE_EXT_BASE + copy * 2u * ST_SECTOR + (part - 1u) * ST_SECTOR;
}
static int st_payload_read(uint32_t obj, uint32_t copy, void *dst, uint32_t len)
{
    uint32_t off = 0, n, part;
    if (len > st_capacity(obj))
        return -1;
    n = len > ST_PAYLOAD_MAX ? ST_PAYLOAD_MAX : len;
    if (n && st_read(st_sector(obj, copy) + ST_PAYLOAD_OFF, dst, n))
        return -1;
    off += n;
    for (part = 1; off < len && part <= 2u; part++) {
        n = len - off > ST_SECTOR ? ST_SECTOR : len - off;
        if (!st_extended(obj) || st_read(st_ext_sector(obj, copy, part), (uint8_t *)dst + off, n))
            return -1;
        off += n;
    }
    return off == len ? 0 : -1;
}
static int st_payload_write(uint32_t obj, uint32_t copy, const void *src, uint32_t len)
{
    uint32_t off = 0, n, part, base, page;
    int rc;
    n = len > ST_PAYLOAD_MAX ? ST_PAYLOAD_MAX : len;
    base = st_sector(obj, copy) + ST_PAYLOAD_OFF;
    for (page = 0; page < n; page += 256u) {
        uint32_t count = n - page > 256u ? 256u : n - page;
        if ((rc = st_prog(base + page, (const uint8_t *)src + page, count)) != 0)
            return rc;
    }
    off += n;
    for (part = 1; off < len && part <= 2u; part++) {
        n = len - off > ST_SECTOR ? ST_SECTOR : len - off;
        base = st_ext_sector(obj, copy, part);
        for (page = 0; page < n; page += 256u) {
            uint32_t count = n - page > 256u ? 256u : n - page;
            if ((rc = st_prog(base + page, (const uint8_t *)src + off + page, count)) != 0)
                return rc;
        }
        off += n;
    }
    return off == len ? 0 : -1;
}

static int st_payload_crc(uint32_t obj, uint32_t copy, uint32_t len, uint32_t *crc)
{
    uint32_t off = 0, n, part, base, c = 0xFFFFFFFFu;
    uint8_t page_buf[256];
    while (off < len) {
        if (off < ST_PAYLOAD_MAX) {
            n = ST_PAYLOAD_MAX - off;
            if (n > sizeof page_buf) n = sizeof page_buf;
            base = st_sector(obj, copy) + ST_PAYLOAD_OFF + off;
        } else {
            uint32_t ext = off - ST_PAYLOAD_MAX;
            part = ext / ST_SECTOR + 1u;
            if (!st_extended(obj) || part > 2u) return -1;
            base = st_ext_sector(obj, copy, part) + ext % ST_SECTOR;
            n = ST_SECTOR - ext % ST_SECTOR;
            if (n > sizeof page_buf) n = sizeof page_buf;
        }
        if (n > len - off) n = len - off;
        if (st_read(base, page_buf, n)) return -1;
        c = st_crc32_add(c, page_buf, n);
        off += n;
    }
    *crc = ~c;
    return 0;
}

static int st_head(uint32_t obj, uint32_t copy, st_hdr_t *h)   /* commit record valid: 0 */
{
    if (obj >= OBJ_COUNT || copy > 1u)
        return -1;
    if (st_read(st_sector(obj, copy), h, sizeof *h))
        return -1;
    if (h->magic != ST_MAGIC || h->type != obj || h->slot != copy || h->len > st_capacity(obj) ||
        h->hcrc != st_crc32(h, sizeof *h - 4u))
        return -1;
    return 0;
}

static int st_body(uint32_t obj, uint32_t copy, const st_hdr_t *h)   /* streaming payload CRC ok: 0 */
{
    uint32_t crc;
    if (st_payload_crc(obj, copy, h->len, &crc) || crc != h->crc) return -1;
    return 0;
}

/* the current copy: the newest valid sequence (A on a tie), -1 when
 * neither is valid. Headers first; the winner's payload is CRC-checked in
 * 256-byte pages without disturbing the staging buffer. */
static int st_current(uint32_t obj, st_hdr_t *h)
{
    st_hdr_t a, b;
    int va = st_head(obj, 0, &a) == 0, vb = st_head(obj, 1, &b) == 0;
    if (vb && (!va || (b.seq != a.seq && b.seq - a.seq < 0x80000000u))) {
        if (st_body(obj, 1, &b) == 0) {
            *h = b;
            return 1;
        }
        vb = 0;
    }
    if (va && st_body(obj, 0, &a) == 0) {
        *h = a;
        return 0;
    }
    if (vb && st_body(obj, 1, &b) == 0) {
        *h = b;
        return 1;
    }
    return -1;
}

/* load the whole object into dst; returns its length, or -1 if it does not fit */
static int st_load(uint32_t obj, void *dst, uint32_t max)
{
    st_hdr_t h;
    int cur;
    if (obj >= OBJ_COUNT || (cur = st_current(obj, &h)) < 0 || h.len > max ||
        st_payload_read(obj, (uint32_t)cur, dst, h.len))
        return -1;
    return (int)h.len;
}

/* save into copy `to` (0 A, 1 B; -1: the one that is not the current copy, as st_save) */
static int st_save_to(uint32_t obj, const void *src, uint32_t len, int to)
{
    uint32_t seq, base;
    int cur, rc;
    st_hdr_t h;
    if (obj >= OBJ_COUNT || len > st_capacity(obj) || to > 1)
        return -1;
    cur = st_current(obj, &h);
    seq = cur < 0 ? 0u : h.seq;
    if (to < 0)
        to = cur == 0 ? 1 : 0;                        /* write the other copy */
    base = st_sector(obj, (uint32_t)to);
    if ((rc = st_erase(base)) != 0)
        return rc;
    if (st_extended(obj) && len > ST_PAYLOAD_MAX) {
        if ((rc = st_erase(st_ext_sector(obj, (uint32_t)to, 1u))) != 0 ||
            (rc = st_erase(st_ext_sector(obj, (uint32_t)to, 2u))) != 0)
            return rc;
    }
    if ((rc = st_payload_write(obj, (uint32_t)to, src, len)) != 0)
        return rc;
    h.magic = ST_MAGIC;
    h.type = (uint16_t)obj;
    h.slot = (uint16_t)to;
    h.seq = seq + 1u;
    h.len = len;
    h.crc = st_crc32(src, len);
    h.rsv[0] = h.rsv[1] = 0xFFFFFFFFu;
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    if ((rc = st_prog(base, &h, sizeof h)) != 0)       /* the commit record, last */
        return rc;
    {   /* read back: a write-protected or failing part must not report SAVED */
        st_hdr_t chk;
        uint32_t c = (uint32_t)to;
        if (st_head(obj, c, &chk) || memcmp(&chk, &h, sizeof h) || st_body(obj, c, &chk))
            return -7;
    }
    return 0;
}

static int st_save(uint32_t obj, const void *src, uint32_t len) { return st_save_to(obj, src, len, -1); }
