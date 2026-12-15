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
    if (asl_track_get(&bank, 11u) || asl_track_get(&bank, 0u)->step[64].time) return 6;
    asl_track_get(&bank, 10u)->eq[0] = -12;
    asl_track_get(&bank, 10u)->engine = 9u;
    if (asl_track_get_const(&bank, 0u)->eq[0] || asl_track_get_const(&bank, 0u)->engine == 9u) return 7;
    bank.count = 4u;
    if (asl_tracks_valid(&bank)) return 8;
    puts("ASL logical tracks: 11 independent 64-step banks, EQ/mixer/MIDI metadata and bounds OK");
    return 0;
}
