/* SPDX-License-Identifier: GPL-3.0-only
 * Host tests for the ASL global voice-pool C prototype.
 */
#include <stdio.h>
#include <stdlib.h>
#include "global_voice_pool.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static asl_vp_voice_t voices[ASL_VP_MAX_VOICES];
static asl_voice_pool_t pool;

static int fill_tracks(uint8_t tracks)
{
    uint8_t t;
    CHECK(asl_vp_init(&pool, voices, tracks, tracks));
    for (t = 0; t < tracks; ++t)
        CHECK(asl_vp_note_on(&pool, t, (uint8_t)(48u + t), 64u) != ASL_VP_NONE);
    for (t = 0; t < tracks; ++t)
        CHECK(asl_vp_count(&pool, t, 0) == 1u);
    return 0;
}

int main(void)
{
    uint8_t t, slot;

    CHECK(fill_tracks(8u) == 0);
    CHECK(asl_vp_note_on(&pool, 0u, 100u, 90u) != ASL_VP_NONE);
    CHECK(asl_vp_count(&pool, 0u, 0) == 1u);

    CHECK(fill_tracks(11u) == 0);
    CHECK(asl_vp_note_on(&pool, 10u, 110u, 90u) != ASL_VP_NONE);
    for (t = 0; t < 11u; ++t)
        CHECK(asl_vp_count(&pool, t, 0) == 1u);

    CHECK(asl_vp_init(&pool, voices, 11u, 16u));
    for (t = 0; t < 11u; ++t)
        CHECK(asl_vp_note_on(&pool, t, (uint8_t)(40u + t), 64u) != ASL_VP_NONE);
    for (t = 0; t < 5u; ++t)
        CHECK(asl_vp_note_on(&pool, 0u, (uint8_t)(80u + t), 20u) != ASL_VP_NONE);
    for (t = 1; t < 11u; ++t)
        CHECK(asl_vp_count(&pool, t, 0) == 1u);
    CHECK(asl_vp_count(&pool, 0u, 0) == 6u);

    CHECK(asl_vp_note_off(&pool, 3u, 43u));
    slot = asl_vp_note_on(&pool, 10u, 120u, 100u);
    CHECK(slot != ASL_VP_NONE);
    CHECK(asl_vp_count(&pool, 3u, 0) == 0u);
    for (t = 0; t < 11u; ++t)
        if (t != 3u)
            CHECK(asl_vp_count(&pool, t, 0) >= 1u);

    CHECK(asl_vp_init(&pool, voices, 11u, 11u));
    for (t = 0; t < 11u; ++t)
        CHECK(asl_vp_note_on(&pool, t, (uint8_t)(50u + t), 64u) != ASL_VP_NONE);
    CHECK(asl_vp_note_on(&pool, 0u, 90u, 5u) != ASL_VP_NONE);
    CHECK(asl_vp_count(&pool, 0u, 0) == 1u);
    for (t = 1; t < 11u; ++t)
        CHECK(asl_vp_count(&pool, t, 0) == 1u);

    CHECK(!asl_vp_init(&pool, voices, 11u, 10u));
    CHECK(!asl_vp_init(&pool, voices, 12u, 12u));
    puts("PASS ASL global voice-pool C prototype: 8/11 reservations, overflow, priority and released-tail stealing");
    return 0;
}
