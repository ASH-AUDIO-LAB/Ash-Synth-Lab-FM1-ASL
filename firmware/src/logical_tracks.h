/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB: compact logical musical tracks, separate from audio render parts.
 *
 * Include after core.h (step_t / NSTEP / NENGINES are defined there).
 * This bank deliberately contains no voice_t, engine scratch or ISR-owned state.
 */
#ifndef ASL_LOGICAL_TRACKS_H
#define ASL_LOGICAL_TRACKS_H

#define ASL_NTRACK 11u
#define ASL_RENDER_SLOTS 4u       /* current bounded audio engines; logical identities remain eleven */
#define ASL_RENDER_NONE 0xFFu
#define ASL_TRACK_BANK_MAGIC 0x41534C31u /* "ASL1" */
#define ASL_TRACK_WIRE_SIZE 3256u       /* 7 tracks x 64 packed 7-byte steps + metadata/header */
#define ASL_TRACK_WIRE_CAP  3584u       /* leaves XDATA sector bytes 0xF00..0xFFF erased */

/* Cycle MIDI output channels 1..16, OMNI and OFF (stored as 0..17).
 * OMNI is accepted as a stored mode; transmit maps it to channel 1. */
static inline uint32_t asl_midi_channel_wrap(uint32_t current, int32_t delta)
{
    int32_t index = (int32_t)(current <= 17u ? current : 0u);
    index = (index + delta % 18 + 18) % 18;
    return (uint32_t)index;
}

/* Wrap the seven externally sequenced tracks (logical IDs 4..10) without
 * depending on encoder delta size. A zero delta deliberately keeps selection. */
static inline uint32_t asl_midi_track_wrap(uint32_t current, int32_t delta)
{
    int32_t index = (int32_t)(current >= 4u && current <= 10u ? current - 4u : 0u);
    index = (index + delta % 7 + 7) % 7;
    return (uint32_t)(4 + index);
}
#define ASL_TRACK_ENABLED 0x01u
#define ASL_TRACK_MUTE    0x02u
#define ASL_TRACK_SOLO    0x04u

typedef struct {
    uint8_t engine;              /* stable engine registry ID */
    uint8_t preset;              /* factory preset; user/FM6 refs are versioned separately */
    uint8_t midi_channel;        /* 0..15, 16=OMNI, 17=OFF (MCH_*) */
    uint8_t flags;               /* ENABLED / MUTE / SOLO */
    int16_t level;               /* P_LEVEL domain */
    int16_t pan;                 /* P_PAN domain */
    int8_t eq[4];                /* four independent per-track EQ gains */
    uint8_t length;              /* 1..64 */
    uint8_t division;            /* sequencer division selector */
    uint8_t swing;               /* track-local swing */
    uint8_t gate;                 /* track-local gate */
    uint8_t render_slot;          /* 0..3 while bound; NONE while queued/unrendered */
    uint8_t clock_phase;          /* per-track master-clock divider accumulator */
    uint8_t step_index;           /* next independent 0..length-1 sequencer cursor */
    uint8_t last_step;            /* step boundary most recently emitted by the logical clock */
    uint16_t loop_count;          /* completed pattern cycles, for 1:2..4:4 conditions */
    uint32_t generation;          /* incremented whenever identity is rebound */
    step_t step[NSTEP];           /* independent 64-step musical pattern */
} asl_logical_track_t;

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t count;
    asl_logical_track_t track[ASL_NTRACK];
} asl_logical_track_bank_t;

/* Initialize only the logical bank; this never allocates or claims an audio part. */
static inline void asl_tracks_init(asl_logical_track_bank_t *bank)
{
    uint32_t t, s, b;
    uint8_t *raw;
    if (!bank) return;
    raw = (uint8_t *)bank;
    for (b = 0; b < sizeof(*bank); ++b) raw[b] = 0u;
    bank->magic = ASL_TRACK_BANK_MAGIC;
    bank->version = 1u;
    bank->count = ASL_NTRACK;
    for (t = 0; t < ASL_NTRACK; ++t) {
        asl_logical_track_t *track = &bank->track[t];
        track->engine = 0u;
        track->midi_channel = (uint8_t)(t & 15u);
        track->flags = ASL_TRACK_ENABLED;
        track->level = 100;
        track->length = NSTEP;
        track->division = 1u;
        track->gate = 100u;
        track->render_slot = ASL_RENDER_NONE;
        track->clock_phase = 0u;
        track->step_index = 0u;
        track->last_step = 0u;
        track->loop_count = 0u;
        track->generation = 1u;
        for (s = 0; s < NSTEP; ++s)
            track->step[s].time = ST_REST;
    }
}

static inline int asl_tracks_valid(const asl_logical_track_bank_t *bank)
{
    return bank && bank->magic == ASL_TRACK_BANK_MAGIC &&
           bank->version == 1u && bank->count == ASL_NTRACK;
}

static inline asl_logical_track_t *asl_track_get(asl_logical_track_bank_t *bank, uint32_t id)
{
    return asl_tracks_valid(bank) && id < ASL_NTRACK ? &bank->track[id] : (asl_logical_track_t *)0;
}

static inline const asl_logical_track_t *asl_track_get_const(const asl_logical_track_bank_t *bank, uint32_t id)
{
    return asl_tracks_valid(bank) && id < ASL_NTRACK ? &bank->track[id] : (const asl_logical_track_t *)0;
}

/* A render slot is a temporary lease, never the logical track identity. A slot can
 * belong to at most one logical track; rebinding advances generation so queued events
 * from the previous owner can be rejected by the scheduler. */
static inline int asl_track_bind(asl_logical_track_bank_t *bank, uint32_t id, uint32_t slot)
{
    uint32_t i;
    asl_logical_track_t *track = asl_track_get(bank, id);
    if (!track || slot >= ASL_RENDER_SLOTS) return 0;
    for (i = 0; i < ASL_NTRACK; ++i)
        if (i != id && bank->track[i].render_slot == slot) return 0;
    if (track->render_slot != slot) {
        track->render_slot = (uint8_t)slot;
        if (++track->generation == 0u) track->generation = 1u;
    }
    return 1;
}

static inline int asl_track_unbind(asl_logical_track_bank_t *bank, uint32_t id)
{
    asl_logical_track_t *track = asl_track_get(bank, id);
    if (!track) return 0;
    if (track->render_slot != ASL_RENDER_NONE) {
        track->render_slot = ASL_RENDER_NONE;
        if (++track->generation == 0u) track->generation = 1u;
    }
    return 1;
}

static inline int asl_track_event_valid(const asl_logical_track_bank_t *bank, uint32_t id,
                                        uint32_t slot, uint32_t generation)
{
    const asl_logical_track_t *track = asl_track_get_const(bank, id);
    return track && slot < ASL_RENDER_SLOTS && track->render_slot == slot &&
           track->generation == generation;
}

/* Return the active solo mask. A zero mask means no solo is engaged.
 * The scheduler computes this once per tick, keeping per-track checks cheap. */
static inline uint16_t asl_midi_tracks_solo_mask(const asl_logical_track_bank_t *bank)
{
    uint16_t mask = 0u;
    uint32_t i;
    if (!asl_tracks_valid(bank)) return 0u;
    for (i = 4u; i < ASL_NTRACK; ++i)
        if ((bank->track[i].flags & (ASL_TRACK_ENABLED | ASL_TRACK_SOLO)) ==
            (ASL_TRACK_ENABLED | ASL_TRACK_SOLO))
            mask |= (uint16_t)(1u << i);
    return mask;
}

/* Compatibility/test helper: solo bits across the complete logical bank. */
static inline uint16_t asl_tracks_solo_mask(const asl_logical_track_bank_t *bank)
{
    uint16_t mask = 0u;
    uint32_t i;
    if (!asl_tracks_valid(bank)) return 0u;
    for (i = 0u; i < ASL_NTRACK; ++i)
        if ((bank->track[i].flags & (ASL_TRACK_ENABLED | ASL_TRACK_SOLO)) ==
            (ASL_TRACK_ENABLED | ASL_TRACK_SOLO))
            mask |= (uint16_t)(1u << i);
    return mask;
}

/* Advance all enabled logical tracks on one incoming master-clock pulse.
 * division is the number of master pulses per logical step (1..255); muted tracks
 * continue advancing so unmute never loses phase. The returned bitmask identifies
 * tracks whose step boundary occurred on this pulse. No audio slot is required. */
static inline uint16_t asl_tracks_clock_tick(asl_logical_track_bank_t *bank)
{
    uint16_t due = 0u;
    uint32_t i;
    if (!asl_tracks_valid(bank)) return 0u;
    for (i = 0; i < ASL_NTRACK; ++i) {
        asl_logical_track_t *track = &bank->track[i];
        uint32_t div, len;
        if (!(track->flags & ASL_TRACK_ENABLED)) continue;
        div = track->division ? track->division : 1u;
        len = track->length;
        if (len < 1u || len > NSTEP) len = NSTEP;
        if (++track->clock_phase >= div) {
            track->clock_phase = 0u;
            track->last_step = track->step_index;
            track->step_index = (uint8_t)((track->step_index + 1u) % len);
            if (!track->step_index) track->loop_count = (uint16_t)((track->loop_count + 1u) % 12u);
            due |= (uint16_t)(1u << i);
        }
    }
    return due;
}

/* Same paired-step swing law as the resident sequencer: even steps lengthen,
 * odd steps shorten, preserving the pair's total duration. */
static inline uint32_t asl_track_swing_step_len(uint32_t base, uint32_t index,
                                                int32_t track_swing, int32_t global_swing)
{
    int32_t swing = track_swing + global_swing;
    int32_t offset;
    if (swing < 0) swing = 0;
    if (swing > 100) swing = 100;
    offset = swing * (int32_t)base / 250;
    return index & 1u ? base - (uint32_t)offset : base + (uint32_t)offset;
}

/* Match the sequencer's 1:2..4:4 / FILL / !FILL conditions for a logical track. */
static inline int asl_track_condition_pass(const asl_logical_track_t *track,
                                           const step_t *step, uint8_t fill)
{
    static const uint8_t a[9] = {1u, 2u, 1u, 2u, 3u, 1u, 2u, 3u, 4u};
    static const uint8_t b[9] = {2u, 2u, 3u, 3u, 3u, 4u, 4u, 4u, 4u};
    uint32_t c;
    if (!track || !step) return 0;
    c = step_cond(step);
    if (!c) return 1;
    if (c == COND_FILL) return fill != 0u;
    if (c == COND_NFILL) return fill == 0u;
    if (c > 9u) return 0;
    return (track->loop_count % b[c - 1u]) == (uint32_t)(a[c - 1u] - 1u);
}

static inline const step_t *asl_track_current_step(const asl_logical_track_bank_t *bank,
                                                    uint32_t id)
{
    const asl_logical_track_t *track = asl_track_get_const(bank, id);
    return track && track->last_step < NSTEP ? &track->step[track->last_step] : (const step_t *)0;
}

static inline int asl_track_set_step(asl_logical_track_bank_t *bank, uint32_t id,
                                     uint32_t index, const step_t *step)
{
    asl_logical_track_t *track = asl_track_get(bank, id);
    if (!track || !step || index >= NSTEP) return 0;
    track->step[index] = *step;
    return 1;
}

#endif /* ASL_LOGICAL_TRACKS_H */
