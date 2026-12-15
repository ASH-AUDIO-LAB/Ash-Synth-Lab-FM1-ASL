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
#define ST_SECTOR 4096u
#define ST_PAYLOAD_OFF 256u
#define ST_PAYLOAD_MAX (ST_SECTOR - ST_PAYLOAD_OFF)
#define ST_XDATA_HEAD_MAX (ST_PAYLOAD_MAX - 256u) /* 3584: preserve first sector's loader tail */
#define ST_XDATA_PAYLOAD_MAX (ST_XDATA_HEAD_MAX + ST_SECTOR - 256u) /* 7424: preserve both sector tails */
#define ST_LOGICAL_TAG 0x41534C32u /* ASL2 sidecar schema */

/* flash map (FL_DATA 0x97000..0xDFFFF, FL_GLOB 0xFC000.., FL_AUTO 0xE5000..0xE6FFF, FL_VBANK 0xE7000): settings 0xFC000, projects
 * 0x97000..0x9EFFF, user sample slots 0xA0000..0xDBFFF (eng_sample.c), user preset banks 0xDC000..0xDFFFF (upreset.c),
 * the user presets' FM6 patches (up_fm6.c, since 1.0.3): copy A 0x9F000, copy B 0xFE000; the autosave (project.c,
 * 1.2): A 0xE5000, B 0xE6000, above the OTA staging (0xE0000..0xE4FFF), in the margin the stock firmware's own update
 * stages into (only ever while the stock firmware runs: a later Felucca finds no valid copy and starts as without one).
 * Those two sectors held the FM6 patch bank of 1.0..1.0.2 (OBJ_FM6BANK, retired): both objects use the same pair,
 * told apart by the commit record's type. The bank is only read, once, to move its patches into the user presets
 * (up_fm6.c upf_boot); the first write of the new object goes to the sector that does not hold the bank's newest
 * copy (st_save_to), so a power cut never loses both.
 * The FM6 voice bank (1.4.1, fm6_vbank.c): 0xE7000, the sector above the autosave, with a commit record of the same
 * kind (type OBJ_FM6VB, not an st_load object); a new bank is first staged in the autosave's older copy (fm6_vbank.c). */
enum { OBJ_SETTINGS, OBJ_PROJECT0, OBJ_UPRESET0 = OBJ_PROJECT0 + 4, OBJ_FM6BANK = OBJ_UPRESET0 + 2, OBJ_UPFM6,
       OBJ_AUTOSAVE, OBJ_LOGICAL0, OBJ_COUNT = OBJ_LOGICAL0 + 5 };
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
    if (obj >= OBJ_LOGICAL0 && obj < OBJ_COUNT)
        return 0xE8000u + (obj - OBJ_LOGICAL0) * 4u * ST_SECTOR + copy * 2u * ST_SECTOR;
    if (obj >= OBJ_UPRESET0)
        return 0xDC000u + (obj - OBJ_UPRESET0) * 2u * ST_SECTOR + copy * ST_SECTOR;
    return 0x97000u + (obj - OBJ_PROJECT0) * 2u * ST_SECTOR + copy * ST_SECTOR;
}

static uint8_t st_buf[ST_XDATA_PAYLOAD_MAX] __attribute__((aligned(4), section(".pool")));   /* (main loop only) */

static int st_head(uint32_t obj, uint32_t copy, st_hdr_t *h)   /* commit record valid: 0 */
{
    if (obj >= OBJ_COUNT || copy > 1u)
        return -1;
    if (st_read(st_sector(obj, copy), h, sizeof *h))
        return -1;
    if (h->magic != ST_MAGIC || h->type != obj || h->slot != copy ||
        h->len > ((obj >= OBJ_LOGICAL0 && obj < OBJ_COUNT) ? ST_XDATA_PAYLOAD_MAX : ST_PAYLOAD_MAX) ||
        h->hcrc != st_crc32(h, sizeof *h - 4u))
        return -1;
    return 0;
}

static int st_body(uint32_t obj, uint32_t copy, const st_hdr_t *h)   /* payload -> st_buf, CRC ok: 0 */
{
    uint32_t base = st_sector(obj, copy), first = h->len;
    if (obj >= OBJ_LOGICAL0 && obj < OBJ_COUNT) {
        if (first > ST_XDATA_HEAD_MAX) first = ST_XDATA_HEAD_MAX;
        if (st_read(base + ST_PAYLOAD_OFF, st_buf, first)) return -1;
        if (h->len > first &&
            st_read(base + ST_SECTOR, st_buf + first, h->len - first)) return -1;
    } else if (st_read(base + ST_PAYLOAD_OFF, st_buf, h->len)) {
        return -1;
    }
    return st_crc32(st_buf, h->len) == h->crc ? 0 : -1;
}

/* the current copy: the newest valid sequence (A on a tie), -1 when
 * neither is valid. Headers first, so only the winner's payload is read (it
 * is left in st_buf); *h gets its header. */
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
    uint32_t i;
    st_hdr_t h;
    if (obj >= OBJ_COUNT || st_current(obj, &h) < 0 || h.len > max)
        return -1;
    for (i = 0; i < h.len; i++)
        ((uint8_t *)dst)[i] = st_buf[i];
    return (int)h.len;
}

/* save into copy `to` (0 A, 1 B; -1: the one that is not the current copy, as st_save) */
static int st_save_to_tag(uint32_t obj, const void *src, uint32_t len, int to,
                           uint32_t tag, uint32_t preserve_tag, int preserve_valid)
{
    uint32_t seq, base, off, max_len;
    int cur, rc, logical = obj >= OBJ_LOGICAL0 && obj < OBJ_COUNT;
    st_hdr_t h;
    if (obj >= OBJ_COUNT || to > 1 || (len && !src))
        return -1;
    max_len = logical ? ST_XDATA_PAYLOAD_MAX : ST_PAYLOAD_MAX;
    if (len > max_len)
        return -1;
    cur = st_current(obj, &h);
    seq = cur < 0 ? 0u : h.seq;
    if (to < 0 && logical && preserve_valid) {
        st_hdr_t a, b;
        int pa = st_head(obj, 0u, &a) == 0 && a.rsv[0] == preserve_tag &&
                 a.rsv[1] == ST_LOGICAL_TAG && st_body(obj, 0u, &a) == 0;
        int pb = st_head(obj, 1u, &b) == 0 && b.rsv[0] == preserve_tag &&
                 b.rsv[1] == ST_LOGICAL_TAG && st_body(obj, 1u, &b) == 0;
        /* Preserve the previous project's matching copy even when a newer sidecar
         * was committed but its matching project record was not. */
        if (pa && !pb) to = 1;
        else if (pb && !pa) to = 0;
        else if (pa && pb) to = cur == 0 ? 1 : 0;
    }
    if (to < 0)
        to = cur == 0 ? 1 : 0;                       /* write the other copy */
    base = st_sector(obj, (uint32_t)to);
    for (off = 0; off < len; off++)
        st_buf[off] = ((const uint8_t *)src)[off];    /* the driver wants RAM sources */
    if ((rc = st_erase(base)) != 0)
        return rc;
    if (logical && (rc = st_erase(base + ST_SECTOR)) != 0)
        return rc;
    if (logical) {
        uint32_t first = len > ST_XDATA_HEAD_MAX ? ST_XDATA_HEAD_MAX : len;
        for (off = 0; off < first; off += 256u) {
            uint32_t n = first - off > 256u ? 256u : first - off;
            if ((rc = st_prog(base + ST_PAYLOAD_OFF + off, st_buf + off, n)) != 0)
                return rc;
        }
        for (off = 0; off < len - first; off += 256u) {
            uint32_t n = len - first - off > 256u ? 256u : len - first - off;
            if ((rc = st_prog(base + ST_SECTOR + off, st_buf + first + off, n)) != 0)
                return rc;
        }
    } else {
        for (off = 0; off < len; off += 256u) {
            uint32_t n = len - off > 256u ? 256u : len - off;
            if ((rc = st_prog(base + ST_PAYLOAD_OFF + off, st_buf + off, n)) != 0)
                return rc;
        }
    }
    h.magic = ST_MAGIC;
    h.type = (uint16_t)obj;
    h.slot = (uint16_t)to;
    h.seq = seq + 1u;
    h.len = len;
    h.crc = st_crc32(st_buf, len);
    h.rsv[0] = logical ? tag : 0xFFFFFFFFu;
    h.rsv[1] = logical ? ST_LOGICAL_TAG : 0xFFFFFFFFu;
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

static int st_save_to(uint32_t obj, const void *src, uint32_t len, int to)
{
    return st_save_to_tag(obj, src, len, to, 0xFFFFFFFFu, 0u, 0);
}

/* Project sidecars carry the CRC of the project record they belong to. A load
 * searches both A/B copies for that CRC, so a failed project commit can fall
 * back to the previous project's still-valid track bank. */
static int st_save_project_tracks(uint32_t slot, const void *src, uint32_t len,
                                  uint32_t project_crc, uint32_t previous_crc, int previous_valid)
{
    if (slot >= 5u) return -1;
    return st_save_to_tag(OBJ_LOGICAL0 + slot, src, len, -1,
                          project_crc, previous_crc, previous_valid);
}

static int st_load_project_tracks(uint32_t slot, void *dst, uint32_t max, uint32_t project_crc)
{
    st_hdr_t h[2];
    int valid[2] = {0, 0}, copy;
    if (slot >= 5u || !dst) return -1;
    for (copy = 0; copy < 2; ++copy)
        if (st_head(OBJ_LOGICAL0 + slot, (uint32_t)copy, &h[copy]) == 0 &&
            h[copy].rsv[0] == project_crc && h[copy].rsv[1] == ST_LOGICAL_TAG &&
            h[copy].len <= max && st_body(OBJ_LOGICAL0 + slot, (uint32_t)copy, &h[copy]) == 0)
            valid[copy] = 1;
    if (!valid[0] && !valid[1]) return -1;
    copy = valid[1] && (!valid[0] ||
            (h[1].seq != h[0].seq && h[1].seq - h[0].seq < 0x80000000u)) ? 1 : 0;
    if (st_body(OBJ_LOGICAL0 + slot, (uint32_t)copy, &h[copy]) != 0) return -1;
    for (uint32_t i = 0; i < h[copy].len; ++i) ((uint8_t *)dst)[i] = st_buf[i];
    return (int)h[copy].len;
}

static int st_save(uint32_t obj, const void *src, uint32_t len) { return st_save_to(obj, src, len, -1); }
