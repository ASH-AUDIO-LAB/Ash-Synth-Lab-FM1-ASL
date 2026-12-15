/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB logical-track bank tests.
 */
#include <stdio.h>
#include <string.h>
#include "../firmware/src/core.h"
#include "../firmware/src/logical_tracks.h"

int main(void)
{
    asl_logical_track_bank_t bank;
    step_t s;
    uint32_t i;
    asl_tracks_init(&bank);
    if (!asl_tracks_valid(&bank) || bank.count != 11u) return 1;
    /* MIDI output channel selector covers 1..16, OMNI and OFF without overflow. */
    if (asl_midi_channel_wrap(0u, -1) != 17u ||
        asl_midi_channel_wrap(17u, 1) != 0u ||
        asl_midi_channel_wrap(15u, 1) != 16u ||
        asl_midi_channel_wrap(16u, 1) != 17u ||
        asl_midi_channel_wrap(0u, 36) != 0u ||
        asl_midi_channel_wrap(17u, -36) != 17u) return 31;
    /* MIDI selector wraps across tracks 5..11 for single and burst encoder deltas. */
    if (asl_midi_track_wrap(4u, 0) != 4u ||
        asl_midi_track_wrap(4u, -1) != 10u ||
        asl_midi_track_wrap(10u, 1) != 4u ||
        asl_midi_track_wrap(7u, 8) != 8u ||
        asl_midi_track_wrap(7u, -8) != 6u ||
        asl_midi_track_wrap(10u, 1000000) != 4u ||
        asl_midi_track_wrap(4u, -1000000) != 10u) return 26;
    for (i = 0; i < ASL_NTRACK; ++i) {
        const asl_logical_track_t *t = asl_track_get_const(&bank, i);
        if (!t || t->length != 64u || t->generation != 1u ||
            t->step[0].time != ST_REST || t->midi_channel != (i & 15u)) return 2;
    }
    memset(&s, 0, sizeof s);
    s.time = ST_NOTE; s.n = 1; s.note[0] = 60; s.vel = 100;
    if (!asl_track_set_step(&bank, 10u, 63u, &s)) return 3;
    if (asl_track_get_const(&bank, 10u)->step[63].note[0] != 60u) return 4;
    if (asl_track_get_const(&bank, 0u)->step[63].time != ST_REST) return 5;
    if (asl_track_get(&bank, 11u) || asl_track_set_step(&bank, 0u, 64u, &s)) return 6;
    asl_track_get(&bank, 10u)->eq[0] = -12;
    asl_track_get(&bank, 10u)->engine = 9u;
    if (asl_track_get_const(&bank, 0u)->eq[0] || asl_track_get_const(&bank, 0u)->engine == 9u) return 7;
    /* MIDI solo only affects the seven externally sequenced tracks. */
    asl_track_get(&bank, 0u)->flags |= ASL_TRACK_SOLO;
    if (asl_midi_tracks_solo_mask(&bank) != 0u) return 27;
    asl_track_get(&bank, 0u)->flags &= (uint8_t)~ASL_TRACK_SOLO;
    if (asl_midi_tracks_solo_mask(&bank) != 0u) return 27;
    asl_track_get(&bank, 5u)->flags |= ASL_TRACK_SOLO;
    if (asl_tracks_solo_mask(&bank) != (uint16_t)(1u << 5)) return 28;
    asl_track_get(&bank, 8u)->flags |= ASL_TRACK_SOLO;
    if (asl_tracks_solo_mask(&bank) != (uint16_t)((1u << 5) | (1u << 8))) return 29;
    asl_track_get(&bank, 5u)->flags &= (uint8_t)~ASL_TRACK_ENABLED;
    if (asl_tracks_solo_mask(&bank) != (uint16_t)(1u << 8)) return 30;
    asl_track_get(&bank, 5u)->flags |= ASL_TRACK_ENABLED;
    asl_track_get(&bank, 5u)->flags &= (uint8_t)~ASL_TRACK_SOLO;
    asl_track_get(&bank, 8u)->flags &= (uint8_t)~ASL_TRACK_SOLO;

    /* Logical identity survives temporary use of one of four audio render slots. */
    if (!asl_track_bind(&bank, 10u, 3u)) return 9;
    {
        uint32_t generation = asl_track_get_const(&bank, 10u)->generation;
        if (!asl_track_event_valid(&bank, 10u, 3u, generation)) return 10;
        if (asl_track_bind(&bank, 9u, 3u)) return 11; /* no duplicate slot owner */
        if (!asl_track_unbind(&bank, 10u)) return 12;
        if (asl_track_event_valid(&bank, 10u, 3u, generation)) return 13; /* stale event */
        if (!asl_track_bind(&bank, 9u, 3u)) return 14;
        if (!asl_track_event_valid(&bank, 9u, 3u, asl_track_get_const(&bank, 9u)->generation)) return 15;
    }
    /* All eleven logical clocks advance independently without render-slot ownership. */
    {
        uint16_t due;
        asl_track_get(&bank, 0u)->division = 1u;
        asl_track_get(&bank, 1u)->division = 2u;
        asl_track_get(&bank, 10u)->division = 3u;
        due = asl_tracks_clock_tick(&bank);
        if (!(due & (1u << 0)) || (due & (1u << 1)) || (due & (1u << 10))) return 16;
        due = asl_tracks_clock_tick(&bank);
        if (!(due & (1u << 0)) || !(due & (1u << 1)) || (due & (1u << 10))) return 17;
        due = asl_tracks_clock_tick(&bank);
        if (!(due & (1u << 0)) || (due & (1u << 1)) || !(due & (1u << 10))) return 18;
        if (asl_track_get_const(&bank, 0u)->step_index != 3u ||
            asl_track_get_const(&bank, 1u)->step_index != 1u ||
            asl_track_get_const(&bank, 10u)->step_index != 1u ||
            asl_track_get_const(&bank, 0u)->last_step != 2u) return 19;
        asl_track_get(&bank, 10u)->flags &= (uint8_t)~ASL_TRACK_ENABLED;
        due = asl_tracks_clock_tick(&bank);
        if (due & (1u << 10)) return 20;
    }
    /* Logical MIDI tracks use the resident sequencer's paired swing law. */
    if (asl_track_swing_step_len(100u, 0u, 0, 100) != 140u ||
        asl_track_swing_step_len(100u, 1u, 0, 100) != 60u ||
        asl_track_swing_step_len(100u, 0u, 20, 20) != 116u ||
        asl_track_swing_step_len(100u, 1u, -100, -100) != 100u ||
        /* Every adjacent pair must preserve exactly two base periods. */
        asl_track_swing_step_len(384u, 0u, 100, 100) +
        asl_track_swing_step_len(384u, 1u, 100, 100) != 768u ||
        asl_track_swing_step_len(384u, 0u, 35, 65) +
        asl_track_swing_step_len(384u, 1u, 35, 65) != 768u ||
        /* Negative inputs clamp to straight timing; excessive positive inputs cap at 100. */
        asl_track_swing_step_len(384u, 0u, -100, -100) != 384u ||
        asl_track_swing_step_len(384u, 1u, 1000, 1000) != 231u) return 25;
    /* Conditions share the resident sequencer's exact loop and FILL semantics. */
    {
        step_t c;
        memset(&c, 0, sizeof c);
        c.probability = COND_FIRST; /* 1:2 */
        asl_track_get(&bank, 0u)->loop_count = 0u;
        if (!asl_track_condition_pass(asl_track_get_const(&bank, 0u), &c, 0u)) return 21;
        asl_track_get(&bank, 0u)->loop_count = 1u;
        if (asl_track_condition_pass(asl_track_get_const(&bank, 0u), &c, 0u)) return 22;
        c.probability = COND_FIRST + COND_FILL - 1u;
        if (asl_track_condition_pass(asl_track_get_const(&bank, 0u), &c, 0u) ||
            !asl_track_condition_pass(asl_track_get_const(&bank, 0u), &c, 1u)) return 23;
        c.probability = COND_FIRST + COND_NFILL - 1u;
        if (!asl_track_condition_pass(asl_track_get_const(&bank, 0u), &c, 0u) ||
            asl_track_condition_pass(asl_track_get_const(&bank, 0u), &c, 1u)) return 24;
    }
    bank.count = 4u;
    if (asl_tracks_valid(&bank)) return 8;
    puts("ASL logical tracks: 11 independent 64-step banks, EQ/mixer/MIDI metadata, eleven independent clock cursors, four-slot leases and stale-event guards OK");
    return 0;
}
