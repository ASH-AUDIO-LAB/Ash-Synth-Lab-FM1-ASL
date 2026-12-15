/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB: compact logical musical tracks, separate from audio render parts.
 *
 * Include after core.h (step_t / NSTEP / NENGINES are defined there).
 * This bank deliberately contains no voice_t, engine scratch or ISR-owned state.
 */
#ifndef ASL_LOGICAL_TRACKS_H
#define ASL_LOGICAL_TRACKS_H

#include <string.h>

#define ASL_NTRACK 11u
#define ASL_TRACK_BANK_MAGIC 0x41534C31u /* "ASL1" */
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
    uint32_t t, s;
    if (!bank) return;
    memset(bank, 0, sizeof(*bank));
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

static inline int asl_track_set_step(asl_logical_track_bank_t *bank, uint32_t id,
                                     uint32_t index, const step_t *step)
{
    asl_logical_track_t *track = asl_track_get(bank, id);
    if (!track || !step || index >= NSTEP) return 0;
    track->step[index] = *step;
    return 1;
}

#endif /* ASL_LOGICAL_TRACKS_H */
