/* SPDX-License-Identifier: GPL-3.0-only */
/* Real C allocator/state test compiled with NPART=11. Host-only; not a target RAM proof. */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <assert.h>

int main(void)
{
    uint32_t i, busy;
    host_tracks_init();
    for (i = 0; i < NPART; ++i) {
        trk[i].engine = 0;             /* ANALOG */
        trk[i].eng_req = 0;
        trk[i].p[P_VOICE] = V_POLY;
        trk[i].p[P_MUTE] = 0;
        trk[i].step[0].note[0] = (uint8_t)(40u + i);
    }
    for (i = 0; i < NPART; ++i) {
        trk_note_on(&trk[i], 48u + i, 100u);
        busy = voices_busy();
        if (busy != i + 1u) {
            fprintf(stderr, "FAIL: after T%u expected %u sounding voices, got %u\n",
                    (unsigned)(i + 1u), (unsigned)(i + 1u), (unsigned)busy);
            return 1;
        }
        if (!trk[i].v[0].active || trk[i].v[0].note != 48u + i) {
            fprintf(stderr, "FAIL: T%u did not retain its own note\n", (unsigned)(i + 1u));
            return 1;
        }
    }
    /* All 11 tracks now hold their protected bass. An extra note must replace
       a voice on its own track, not steal another track's only note. */
    trk_note_on(&trk[0], 72u, 100u);
    if (voices_busy() != NVOICE_BUDGET) {
        fprintf(stderr, "FAIL: global voice budget exceeded or under-filled\n");
        return 1;
    }
    if (!trk[0].v[0].active || trk[0].v[0].note != 72u) {
        fprintf(stderr, "FAIL: T1 did not recycle its own voice\n");
        return 1;
    }
    for (i = 1; i < NPART; ++i) {
        if (!trk[i].v[0].active || trk[i].v[0].note != 48u + i) {
            fprintf(stderr, "FAIL: extra T1 note damaged T%u\n", (unsigned)(i + 1u));
            return 1;
        }
    }
    for (i = 0; i < NPART; ++i) {
        if (trk[i].step[0].note[0] != 40u + i) {
            fprintf(stderr, "FAIL: pattern state is not independent on T%u\n", (unsigned)(i + 1u));
            return 1;
        }
    }
    printf("PASS: %u independent tracks; global voice budget=%u; sizeof(track_t)=%u; track array=%u bytes\n",
           (unsigned)NPART, (unsigned)NVOICE_BUDGET,
           (unsigned)sizeof(track_t), (unsigned)sizeof(trk));
    return 0;
}
