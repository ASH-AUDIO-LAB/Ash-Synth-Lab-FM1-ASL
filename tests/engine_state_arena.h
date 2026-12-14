/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB: variable-size engine-state arena prototype.
 *
 * Host-side allocation planner only. It is not connected to the FM-1 audio
 * ISR or engine_t.mem. Reconfiguration is a control-thread operation.
 */
#ifndef ASL_ENGINE_STATE_ARENA_H
#define ASL_ENGINE_STATE_ARENA_H

#include <stddef.h>
#include <stdint.h>

#define ASL_ARENA_MAX_TRACKS 11u
#define ASL_ARENA_NONE 0xFFFFu

typedef struct {
    uint16_t offset;
    uint16_t size;
    uint8_t alignment;
    uint8_t active;
} asl_arena_slot_t;

typedef struct {
    uint16_t capacity;
    uint8_t tracks;
    uint8_t reserved;
    asl_arena_slot_t slot[ASL_ARENA_MAX_TRACKS];
} asl_engine_arena_t;

static inline uint32_t asl_arena_align_up(uint32_t value, uint8_t alignment)
{
    return (value + (uint32_t)alignment - 1u) & ~((uint32_t)alignment - 1u);
}

/* Rebuild the complete layout atomically. sizes[i]==0 releases track i.
 * Alignment must be a power of two, at most 16. No memory is moved here:
 * callers must perform this before audio starts, then bind engine state.
 */
static inline int asl_arena_plan(asl_engine_arena_t *arena,
                                 uint16_t capacity,
                                 uint8_t tracks,
                                 const uint16_t *sizes,
                                 const uint8_t *alignments)
{
    asl_arena_slot_t next[ASL_ARENA_MAX_TRACKS];
    uint32_t cursor = 0u;
    uint32_t i;

    if (!arena || !sizes || !alignments || tracks == 0u ||
        tracks > ASL_ARENA_MAX_TRACKS || capacity == 0u)
        return 0;

    for (i = 0; i < ASL_ARENA_MAX_TRACKS; ++i) {
        next[i].offset = ASL_ARENA_NONE;
        next[i].size = 0u;
        next[i].alignment = 1u;
        next[i].active = 0u;
    }

    for (i = 0; i < tracks; ++i) {
        uint8_t a = alignments[i] ? alignments[i] : 1u;
        if ((a & (uint8_t)(a - 1u)) != 0u || a > 16u)
            return 0;
        if (sizes[i] == 0u)
            continue;
        cursor = asl_arena_align_up(cursor, a);
        if (cursor > capacity || sizes[i] > (uint32_t)capacity - cursor)
            return 0;
        next[i].offset = (uint16_t)cursor;
        next[i].size = sizes[i];
        next[i].alignment = a;
        next[i].active = 1u;
        cursor += sizes[i];
    }

    /* Commit only after every track fits: failed plans preserve old layout. */
    arena->capacity = capacity;
    arena->tracks = tracks;
    arena->reserved = 0u;
    for (i = 0; i < ASL_ARENA_MAX_TRACKS; ++i)
        arena->slot[i] = next[i];
    return 1;
}

static inline int asl_arena_valid(const asl_engine_arena_t *arena)
{
    uint32_t i, j;
    if (!arena || arena->tracks == 0u ||
        arena->tracks > ASL_ARENA_MAX_TRACKS)
        return 0;
    for (i = 0; i < arena->tracks; ++i) {
        const asl_arena_slot_t *a = &arena->slot[i];
        if (!a->active)
            continue;
        if (a->offset == ASL_ARENA_NONE || a->size == 0u ||
            (a->offset & (a->alignment - 1u)) != 0u ||
            (uint32_t)a->offset + a->size > arena->capacity)
            return 0;
        for (j = i + 1u; j < arena->tracks; ++j) {
            const asl_arena_slot_t *b = &arena->slot[j];
            if (b->active && a->offset < (uint32_t)b->offset + b->size &&
                b->offset < (uint32_t)a->offset + a->size)
                return 0;
        }
    }
    return 1;
}

#endif
