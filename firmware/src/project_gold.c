/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB Gold project wire format (FUNB).
 *
 * Included after project.c: this codec deliberately does not reuse FUN10's
 * four-track chain, MIDI or motion records. Runtime integration is gated on
 * NTRK=11 and the target RAM/CPU budget.
 */
#define PROJ_GOLD_MAGIC 0x46554E42u /* "FUNB" */
#define PROJ_GOLD_TRACK_BYTES (P_COUNT + 2u + NSTEP * 9u)
#define PROJ_GOLD_CHAIN_OFF (68u + PROJ_GOLD_MAX_TRACKS * PROJ_GOLD_TRACK_BYTES)
#define PROJ_GOLD_MOTION_OFF (PROJ_GOLD_CHAIN_OFF + PROJ_GOLD_CHAIN_BYTES)
#define PROJ_GOLD_MIDI_OFF (PROJ_GOLD_MOTION_OFF + PROJ_GOLD_MOTION_BYTES)
#define PROJ_GOLD_FM6_OFF (PROJ_GOLD_MIDI_OFF + PROJ_GOLD_MIDI_BYTES)
#define PROJ_GOLD_NAME_OFF (PROJ_GOLD_FM6_OFF + PROJ_GOLD_MAX_TRACKS * FM6_PACKED)
#define PROJ_GOLD_SUM_OFF (PROJ_GOLD_NAME_OFF + PROJ_NAME_LEN)
_Static_assert(PROJ_GOLD_SUM_OFF + 4u == PROJ_GOLD_MAX_SIZE, "FUNB offsets and size");

typedef motion_event_t proj_gold_motion_event_t;
typedef motion_store_t proj_gold_motion_t; /* widened runtime motion model: 16-bit place and 11-bit on mask */
_Static_assert(sizeof(proj_gold_motion_event_t) == 4u && sizeof(proj_gold_motion_t) == PROJ_GOLD_MOTION_BYTES, "FUNB motion model");
typedef struct {
    uint8_t slot[PROJ_GOLD_MAX_TRACKS];
    uint8_t repeat;
} proj_gold_chain_row_t;
typedef struct {
    uint8_t count, rsv[3];
    proj_gold_chain_row_t row[CHAIN_ROWS];
} proj_gold_chain_t;
typedef struct {
    int16_t p[P_COUNT];
    uint8_t engine, preset;
    step_t step[NSTEP];
} proj_gold_track_t;
typedef struct {
    int16_t g[G_COUNT];
    uint8_t sel, parts, phys, rsv;
    proj_gold_track_t t[PROJ_GOLD_MAX_TRACKS];
    proj_gold_chain_t chain;
    proj_gold_motion_t motion;
    uint8_t fm6[PROJ_GOLD_MAX_TRACKS][FM6_PACKED];
    uint8_t mch[PROJ_GOLD_MAX_TRACKS];
    char name[PROJ_NAME_LEN];
} proj_gold_project_t;
typedef union {
    uint32_t align;
    uint8_t raw[PROJ_GOLD_MAX_SIZE];
} proj_gold_store_t;

int proj_gold_pack(proj_gold_store_t *out, const proj_gold_project_t *q);
int proj_gold_unpack(proj_gold_project_t *q, const uint8_t *b, uint32_t len);
int proj_gold_to_runtime(project_t *dst, const proj_gold_project_t *src);
int proj_gold_from_runtime(proj_gold_project_t *dst, const project_t *src);

_Static_assert(sizeof(proj_gold_chain_t) == PROJ_GOLD_CHAIN_BYTES, "FUNB chain record");
_Static_assert(PROJ_GOLD_MAX_SIZE <= ST_PROJECT_PAYLOAD_MAX, "FUNB fits expanded A/B flash storage");

#if NTRK == PROJ_GOLD_MAX_TRACKS
/* FUNB and the runtime project have the same payload fields, except that
 * project_t adds magic/size before them and a checksum after them. Reuse one
 * aligned work area: no second full-project RAM allocation is needed. */
_Static_assert(__builtin_offsetof(project_t, g) == 8u, "runtime project header prefix");
_Static_assert(__builtin_offsetof(project_t, t) == __builtin_offsetof(proj_gold_project_t, t) + 8u,
               "FUNB/runtime track layout");
_Static_assert(__builtin_offsetof(project_t, chain) == __builtin_offsetof(proj_gold_project_t, chain) + 8u,
               "FUNB/runtime chain layout");
_Static_assert(__builtin_offsetof(project_t, motion) == __builtin_offsetof(proj_gold_project_t, motion) + 8u,
               "FUNB/runtime motion layout");
_Static_assert(sizeof(project_t) == sizeof(proj_gold_project_t) + 12u,
               "FUNB/runtime scratch overlay size");
static union {
    project_t runtime;
    proj_gold_project_t gold;
} proj_work __attribute__((section(".pool")));
static project_t *proj_scratch_ptr(void) { return &proj_work.runtime; }
static void proj_gold_move_right(uint8_t *dst, const uint8_t *src, uint32_t n)
{
    while (n) { --n; dst[n] = src[n]; }
}
static void proj_gold_move_left(uint8_t *dst, const uint8_t *src, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) dst[i] = src[i];
}

#endif

static int proj_gold_import_runtime(project_t *dst, const uint8_t *b, uint32_t len)
{
#if NTRK == PROJ_GOLD_MAX_TRACKS
    if (!proj_gold_unpack(&proj_work.gold, b, len)) return 0;
    return proj_gold_to_runtime(dst, &proj_work.gold);
#else
    (void)dst; (void)b; (void)len;
    return 0;
#endif
}

static int proj_gold_export_runtime(uint8_t *b, const project_t *src)
{
#if NTRK == PROJ_GOLD_MAX_TRACKS
    int ok;
    if (!proj_gold_from_runtime(&proj_work.gold, src)) return 0;
    ok = proj_gold_pack((proj_gold_store_t *)b, &proj_work.gold);
    if (src == &proj_work.runtime)
        (void)proj_gold_to_runtime(&proj_work.runtime, &proj_work.gold);
    return ok;
#else
    (void)b; (void)src;
    return 0;
#endif
}

static int proj_gold_chain_valid(const proj_gold_chain_t *c)
{
    uint32_t i, k;
    if (c->count > CHAIN_ROWS) return 0;
    for (i = 0; i < c->count; i++) {
        if (!c->row[i].repeat || c->row[i].repeat > 16u) return 0;
        for (k = 0; k < PROJ_GOLD_MAX_TRACKS; k++)
            if (c->row[i].slot[k] > CHAIN_SILENT) return 0;
    }
    return 1;
}

static int proj_gold_motion_valid(const proj_gold_motion_t *m)
{
    uint32_t i, j;
    if (m->count > MOTION_MAX || m->rsv || (m->on & ~((1u << PROJ_GOLD_MAX_TRACKS) - 1u))) return 0;
    for (i = 0; i < m->count; i++) {
        const proj_gold_motion_event_t *e = &m->event[i];
        if (e->place >= PROJ_GOLD_MAX_TRACKS * NSTEP ||
            !motion_param(MOTION_ID(e)) || e->value < -64 || e->value > 127) return 0;
        for (j = 0; j < i; j++)
            if (m->event[j].place == e->place && (m->event[j].param & 0x7Fu) == (e->param & 0x7Fu))
                return 0;
    }
    return 1;
}

static void proj_gold_motion_write(uint8_t *b, const proj_gold_motion_t *m)
{
    uint32_t i;
    b[0] = m->count;
    b[1] = (uint8_t)m->on;
    b[2] = (uint8_t)(m->on >> 8);
    b[3] = 0;
    for (i = 0; i < MOTION_MAX; i++) {
        uint8_t *d = b + 4u + 4u * i;
        uint16_t p = i < m->count ? m->event[i].place : 0u;
        d[0] = (uint8_t)p;
        d[1] = (uint8_t)(p >> 8);
        d[2] = i < m->count ? m->event[i].param : 0u;
        d[3] = i < m->count ? (uint8_t)m->event[i].value : 0u;
    }
}

static int proj_gold_motion_read(proj_gold_motion_t *m, const uint8_t *b)
{
    uint32_t i;
    memset(m, 0, sizeof *m);
    m->count = b[0];
    m->on = (uint16_t)(b[1] | (uint16_t)b[2] << 8);
    if (b[3]) return 0;
    if (m->count > MOTION_MAX) return 0;
    for (i = 0; i < m->count; i++) {
        const uint8_t *s = b + 4u + 4u * i;
        m->event[i].place = (uint16_t)(s[0] | (uint16_t)s[1] << 8);
        m->event[i].param = s[2];
        m->event[i].value = (int8_t)s[3];
    }
    return proj_gold_motion_valid(m);
}

/* FUNB MIDI map: eleven 5-bit channel selectors plus the TRACK-routing flag. */
static void proj_gold_midi_write(uint8_t *b, const proj_gold_project_t *q)
{
    uint64_t v = 0;
    uint32_t i;
    for (i = 0; i < PROJ_GOLD_MAX_TRACKS; i++)
        v |= (uint64_t)(q->mch[i] & 31u) << (5u * i);
    if (q->g[G_ROUTE] == ROUTE_TRACK) v |= (uint64_t)1u << 55;
    for (i = 0; i < PROJ_GOLD_MIDI_BYTES; i++) b[i] = (uint8_t)(v >> (8u * i));
}
static int proj_gold_midi_read(proj_gold_project_t *q, const uint8_t *b)
{
    uint64_t v = 0;
    uint32_t i;
    for (i = 0; i < PROJ_GOLD_MIDI_BYTES; i++) v |= (uint64_t)b[i] << (8u * i);
    for (i = 0; i < PROJ_GOLD_MAX_TRACKS; i++) {
        uint32_t ch = (uint32_t)((v >> (5u * i)) & 31u);
        if (ch >= MCH_N) return 0;
        q->mch[i] = (uint8_t)ch;
    }
    if ((v >> 55) & 1u) q->g[G_ROUTE] = ROUTE_TRACK;
    return 1;
}

int proj_gold_pack(proj_gold_store_t *out, const proj_gold_project_t *q)
{
    uint8_t *b = out->raw;
    uint32_t pos = 68u, t, i, j, sum;
    uint32_t magic = PROJ_GOLD_MAGIC, size = PROJ_GOLD_MAX_SIZE;
    if (q->sel >= PROJ_GOLD_MAX_TRACKS || q->parts != PROJ_GOLD_MAX_TRACKS ||
        q->phys > PROJ_PHYS || !proj_gold_chain_valid(&q->chain) ||
        !proj_gold_motion_valid(&q->motion) || P_COUNT > 127u) return 0;
    for (i = 0; i < PROJ_GOLD_MAX_TRACKS; i++) if (q->mch[i] >= MCH_N) return 0;
    memset(out, 0, sizeof *out);
    memcpy(b, &magic, 4); memcpy(b + 4, &size, 4);
    memcpy(b + 8, q->g, sizeof q->g);
    b[62] = q->sel; b[63] = q->parts; b[64] = q->phys; b[66] = P_COUNT; b[67] = 1u;
    for (t = 0; t < PROJ_GOLD_MAX_TRACKS; t++) {
        if (q->t[t].engine >= NENGINES) return 0;
        for (i = 0; i < P_COUNT; i++) {
            int32_t p = q->t[t].p[i];
            if (p < -64 || p > 127) return 0;
            b[pos++] = (uint8_t)(p + 64);
        }
        b[pos++] = q->t[t].engine; b[pos++] = q->t[t].preset;
        for (i = 0; i < NSTEP; i++) {
            const step_t *s = &q->t[t].step[i];
            uint32_t rat = step_ratchet(s) - 1u;
            uint32_t nd = (uint32_t)step_nudge(s) & 15u;
            if (s->n > 4u || s->time > ST_REST ||
                (s->flags & ~(3u | SF_RATCH | SF_NUDGE)) ||
                s->probability >= COND_FIRST + NCOND || (s->acc & ~s->hit)) return 0;
            for (j = 0; j < 4u; j++)
                b[pos++] = (uint8_t)((s->note[j] > 127u ? 127u : s->note[j]) | ((nd >> j & 1u) << 7));
            b[pos++] = (uint8_t)(s->n | s->time << 3 | (s->flags & 3u) << 5);
            b[pos++] = (uint8_t)((s->vel > 127u ? 127u : s->vel) | (rat & 1u) << 7);
            b[pos++] = s->hit;
            b[pos++] = s->acc;
            b[pos++] = (uint8_t)(s->probability | (rat >> 1) << 7);
        }
    }
    if (pos != PROJ_GOLD_CHAIN_OFF) return 0;
    {
        uint8_t *d = b + pos;
        d[0] = q->chain.count; d[1] = d[2] = d[3] = 0;
        pos += 4u;
        for (i = 0; i < CHAIN_ROWS; i++) {
            memcpy(b + pos, q->chain.row[i].slot, PROJ_GOLD_MAX_TRACKS);
            pos += PROJ_GOLD_MAX_TRACKS;
            b[pos++] = q->chain.row[i].repeat;
        }
    }
    if (pos != PROJ_GOLD_MOTION_OFF) return 0;
    proj_gold_motion_write(b + pos, &q->motion); pos += PROJ_GOLD_MOTION_BYTES;
    proj_gold_midi_write(b + pos, q); pos += PROJ_GOLD_MIDI_BYTES;
    for (t = 0; t < PROJ_GOLD_MAX_TRACKS; t++) {
        for (i = 0; i < FM6_PACKED; i++) {
            if (q->fm6[t][i] > 127u) return 0;
            b[pos++] = q->fm6[t][i];
        }
    }
    if (pos != PROJ_GOLD_NAME_OFF) return 0;
    {
        char n[PROJ_NAME_LEN + 1u];
        proj_name_get(n, (const uint8_t *)q->name);
        memcpy(b + pos, n, PROJ_NAME_LEN);
        pos += PROJ_NAME_LEN;
    }
    if (pos != PROJ_GOLD_SUM_OFF) return 0;
    sum = proj_hash(b, PROJ_GOLD_SUM_OFF);
    memcpy(b + pos, &sum, 4u);
    return 1;
}

int proj_gold_unpack(proj_gold_project_t *q, const uint8_t *b, uint32_t len)
{
    uint32_t pos = 68u, t, i, j, magic, size, sum;
    if (len != PROJ_GOLD_MAX_SIZE) return 0;
    memcpy(&magic, b, 4); memcpy(&size, b + 4, 4);
    memcpy(&sum, b + PROJ_GOLD_SUM_OFF, 4);
    if (magic != PROJ_GOLD_MAGIC || size != PROJ_GOLD_MAX_SIZE ||
        sum != proj_hash(b, PROJ_GOLD_SUM_OFF) || b[65] || b[66] != P_COUNT || b[67] != 1u ||
        b[62] >= PROJ_GOLD_MAX_TRACKS || b[63] != PROJ_GOLD_MAX_TRACKS || b[64] > PROJ_PHYS)
        return 0;
    memset(q, 0, sizeof *q);
    memcpy(q->g, b + 8, sizeof q->g);
    q->sel = b[62]; q->parts = b[63]; q->phys = b[64];
    for (t = 0; t < PROJ_GOLD_MAX_TRACKS; t++) {
        for (i = 0; i < P_COUNT; i++) q->t[t].p[i] = (int16_t)b[pos++] - 64;
        q->t[t].engine = b[pos++]; q->t[t].preset = b[pos++];
        if (q->t[t].engine >= NENGINES) return 0;
        for (i = 0; i < NSTEP; i++) {
            step_t *s = &q->t[t].step[i];
            uint32_t meta, nd = 0;
            for (j = 0; j < 4u; j++) {
                nd |= (uint32_t)(b[pos] >> 7) << j;
                s->note[j] = b[pos++] & 127u;
            }
            meta = b[pos++];
            s->n = meta & 7u; s->time = (meta >> 3) & 3u; s->flags = (meta >> 5) & 3u;
            s->vel = b[pos] & 127u; meta |= (b[pos++] & 128u) << 1;
            s->hit = b[pos++]; s->acc = b[pos++];
            s->probability = b[pos] & 127u; meta |= (b[pos++] & 128u) << 2;
            if ((meta & 255u) > 127u || s->n > 4u || s->time > ST_REST ||
                s->probability >= COND_FIRST + NCOND || (s->acc & ~s->hit)) return 0;
            step_set_ratchet(s, (meta >> 8) + 1u);
            step_set_nudge(s, (int32_t)(nd ^ 8u) - 8);
        }
    }
    if (pos != PROJ_GOLD_CHAIN_OFF) return 0;
    q->chain.count = b[pos];
    if (b[pos + 1u] || b[pos + 2u] || b[pos + 3u]) return 0;
    pos += 4u;
    for (i = 0; i < CHAIN_ROWS; i++) {
        memcpy(q->chain.row[i].slot, b + pos, PROJ_GOLD_MAX_TRACKS);
        pos += PROJ_GOLD_MAX_TRACKS;
        q->chain.row[i].repeat = b[pos++];
    }
    if (!proj_gold_chain_valid(&q->chain) || pos != PROJ_GOLD_MOTION_OFF) return 0;
    if (!proj_gold_motion_read(&q->motion, b + pos)) return 0;
    pos += PROJ_GOLD_MOTION_BYTES;
    if (!proj_gold_midi_read(q, b + pos)) return 0;
    pos += PROJ_GOLD_MIDI_BYTES;
    for (t = 0; t < PROJ_GOLD_MAX_TRACKS; t++)
        for (i = 0; i < FM6_PACKED; i++) {
            if (b[pos] > 127u) return 0;
            q->fm6[t][i] = b[pos++];
        }
    if (pos != PROJ_GOLD_NAME_OFF) return 0;
    for (i = 0; i < PROJ_NAME_LEN; i++) {
        uint8_t ch = b[pos + i];
        if (ch && (ch < 32u || ch > 126u)) return 0;
        if (!ch) for (j = i + 1u; j < PROJ_NAME_LEN; j++) if (b[pos + j]) return 0;
        q->name[i] = (char)ch;
    }
    return 1;
}


/* Runtime bridges are compiled only in an eleven-track build. The current
 * four-track beta can parse/test FUNB but must never truncate it into four. */
int proj_gold_to_runtime(project_t *dst, const proj_gold_project_t *src)
{
#if NTRK == PROJ_GOLD_MAX_TRACKS
    uint32_t i;
    if (src->sel >= NTRK || src->parts != NTRK || src->phys > PROJ_PHYS ||
        !proj_gold_chain_valid(&src->chain) || !proj_gold_motion_valid(&src->motion)) return 0;
    if ((const void *)dst == (const void *)src) {
        proj_gold_move_right((uint8_t *)dst + 8u, (const uint8_t *)src, sizeof *src);
        dst->magic = PROJ_MAGIC; dst->size = sizeof *dst;
        dst->sum = proj_sum(dst);
        return proj_engines_ok(dst);
    }
    memset(dst, 0, sizeof *dst);
    dst->magic = PROJ_MAGIC; dst->size = sizeof *dst;
    memcpy(dst->g, src->g, sizeof dst->g);
    dst->sel = src->sel; dst->parts = src->parts; dst->phys = src->phys;
    for (i = 0; i < NTRK; i++) {
        memcpy(dst->t[i].p, src->t[i].p, sizeof dst->t[i].p);
        dst->t[i].engine = src->t[i].engine;
        dst->t[i].preset = src->t[i].preset;
        memcpy(dst->t[i].step, src->t[i].step, sizeof dst->t[i].step);
        memcpy(dst->fm6[i], src->fm6[i], FM6_PACKED);
        dst->mch[i] = src->mch[i];
    }
    dst->chain.count = src->chain.count;
    memcpy(dst->chain.rsv, src->chain.rsv, sizeof dst->chain.rsv);
    for (i = 0; i < CHAIN_ROWS; i++) {
        memcpy(dst->chain.row[i].slot, src->chain.row[i].slot, NTRK);
        dst->chain.row[i].repeat = src->chain.row[i].repeat;
    }
    dst->motion = src->motion;
    memcpy(dst->name, src->name, sizeof dst->name);
    dst->sum = proj_sum(dst);
    return proj_engines_ok(dst);
#else
    (void)dst; (void)src;
    return 0;
#endif
}

int proj_gold_from_runtime(proj_gold_project_t *dst, const project_t *src)
{
#if NTRK == PROJ_GOLD_MAX_TRACKS
    uint32_t i;
    if (src->sel >= NTRK || src->parts != NTRK ||
        !chain_valid(&src->chain) || !motion_valid(&src->motion) || !proj_engines_ok(src)) return 0;
    if ((const void *)dst == (const void *)src) {
        proj_gold_move_left((uint8_t *)dst, (const uint8_t *)src + 8u, sizeof *dst);
        return 1;
    }
    memset(dst, 0, sizeof *dst);
    memcpy(dst->g, src->g, sizeof dst->g);
    dst->sel = src->sel; dst->parts = src->parts; dst->phys = src->phys;
    for (i = 0; i < NTRK; i++) {
        memcpy(dst->t[i].p, src->t[i].p, sizeof dst->t[i].p);
        dst->t[i].engine = src->t[i].engine;
        dst->t[i].preset = src->t[i].preset;
        memcpy(dst->t[i].step, src->t[i].step, sizeof dst->t[i].step);
        memcpy(dst->fm6[i], src->fm6[i], FM6_PACKED);
        dst->mch[i] = src->mch[i];
    }
    dst->chain.count = src->chain.count;
    memcpy(dst->chain.rsv, src->chain.rsv, sizeof dst->chain.rsv);
    for (i = 0; i < CHAIN_ROWS; i++) {
        memcpy(dst->chain.row[i].slot, src->chain.row[i].slot, NTRK);
        dst->chain.row[i].repeat = src->chain.row[i].repeat;
    }
    dst->motion = src->motion;
    memcpy(dst->name, src->name, sizeof dst->name);
    return 1;
#else
    (void)dst; (void)src;
    return 0;
#endif
}
