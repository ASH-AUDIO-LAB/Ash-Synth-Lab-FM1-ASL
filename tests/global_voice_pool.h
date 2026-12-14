/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB: global voice-pool C prototype.
 *
 * Host-tested allocation policy for the 8/11-track redesign. This module is
 * intentionally not wired into the audio ISR yet: production integration must
 * first replace track_t's embedded voice arrays and adapt engine/DRUM ownership.
 */
#ifndef ASL_GLOBAL_VOICE_POOL_H
#define ASL_GLOBAL_VOICE_POOL_H

#include <stdint.h>
#include <stddef.h>

#define ASL_VP_MAX_TRACKS 11u
#define ASL_VP_MAX_VOICES 22u
#define ASL_VP_NONE 0xFFu

typedef struct {
    uint8_t owner;
    uint8_t note;
    uint8_t priority;
    uint8_t active;
    uint8_t released;
    uint8_t reserved[3];
    uint32_t age;
} asl_vp_voice_t;

typedef struct {
    asl_vp_voice_t *voices;
    uint8_t tracks;
    uint8_t budget;
    uint16_t reserved;
    uint32_t clock;
} asl_voice_pool_t;

static inline int asl_vp_init(asl_voice_pool_t *pool,
                              asl_vp_voice_t *voices,
                              uint8_t tracks, uint8_t budget)
{
    uint32_t i;
    if (!pool || !voices || tracks == 0u || tracks > ASL_VP_MAX_TRACKS ||
        budget < tracks || budget > ASL_VP_MAX_VOICES)
        return 0;
    pool->voices = voices;
    pool->tracks = tracks;
    pool->budget = budget;
    pool->reserved = 0u;
    pool->clock = 0u;
    for (i = 0; i < budget; ++i) {
        voices[i].owner = ASL_VP_NONE;
        voices[i].note = 0u;
        voices[i].priority = 0u;
        voices[i].active = 0u;
        voices[i].released = 0u;
        voices[i].age = 0u;
    }
    return 1;
}

static inline uint8_t asl_vp_count(const asl_voice_pool_t *pool,
                                   uint8_t track, int include_released)
{
    uint32_t i;
    uint8_t n = 0u;
    for (i = 0; i < pool->budget; ++i) {
        const asl_vp_voice_t *v = &pool->voices[i];
        if (v->active && v->owner == track &&
            (include_released || !v->released))
            ++n;
    }
    return n;
}

/* Return the oldest released tail first, then the lowest-priority overflow
 * voice. A track's sole held voice is never taken from another track. */
static inline uint8_t asl_vp_victim(const asl_voice_pool_t *pool,
                                    uint8_t requester)
{
    uint32_t i;
    uint8_t best = ASL_VP_NONE;
    uint32_t best_age = 0xFFFFFFFFu;
    uint8_t best_priority = 0xFFu;

    for (i = 0; i < pool->budget; ++i) {
        const asl_vp_voice_t *v = &pool->voices[i];
        if (v->active && v->released && v->age < best_age) {
            best = (uint8_t)i;
            best_age = v->age;
        }
    }
    if (best != ASL_VP_NONE)
        return best;

    for (i = 0; i < pool->budget; ++i) {
        const asl_vp_voice_t *v = &pool->voices[i];
        if (!v->active || v->released ||
            asl_vp_count(pool, v->owner, 0) <= 1u)
            continue;
        if (best == ASL_VP_NONE || v->priority < best_priority ||
            (v->priority == best_priority && v->age < best_age)) {
            best = (uint8_t)i;
            best_priority = v->priority;
            best_age = v->age;
        }
    }
    if (best != ASL_VP_NONE)
        return best;

    /* Only the requesting track may replace its own last held note. */
    best_age = 0xFFFFFFFFu;
    for (i = 0; i < pool->budget; ++i) {
        const asl_vp_voice_t *v = &pool->voices[i];
        if (v->active && v->owner == requester && v->age < best_age) {
            best = (uint8_t)i;
            best_age = v->age;
        }
    }
    return best;
}

/* Returns a pool slot or ASL_VP_NONE. */
static inline uint8_t asl_vp_note_on(asl_voice_pool_t *pool,
                                     uint8_t track, uint8_t note,
                                     uint8_t priority)
{
    uint32_t i;
    uint8_t slot = ASL_VP_NONE;
    if (!pool || track >= pool->tracks)
        return ASL_VP_NONE;

    for (i = 0; i < pool->budget; ++i) {
        if (!pool->voices[i].active) {
            slot = (uint8_t)i;
            break;
        }
    }
    if (slot == ASL_VP_NONE) {
        slot = asl_vp_victim(pool, track);
    }
    if (slot == ASL_VP_NONE) {
        return ASL_VP_NONE;
    }

    ++pool->clock;
    pool->voices[slot].owner = track;
    pool->voices[slot].note = note;
    pool->voices[slot].priority = priority;
    pool->voices[slot].active = 1u;
    pool->voices[slot].released = 0u;
    pool->voices[slot].age = pool->clock;
    return slot;
}

/* Release the newest matching repeated note on the requesting track. */
static inline int asl_vp_note_off(asl_voice_pool_t *pool,
                                  uint8_t track, uint8_t note)
{
    uint32_t i;
    uint8_t best = ASL_VP_NONE;
    uint32_t best_age = 0u;
    if (!pool || track >= pool->tracks)
        return 0;
    for (i = 0; i < pool->budget; ++i) {
        const asl_vp_voice_t *v = &pool->voices[i];
        if (v->active && !v->released && v->owner == track &&
            v->note == note && v->age >= best_age) {
            best = (uint8_t)i;
            best_age = v->age;
        }
    }
    if (best == ASL_VP_NONE) {
        return 0;
    }
    pool->voices[best].released = 1u;
    return 1;
}

#endif
