/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB — compact A/B performance scenes.
 *
 * Scenes deliberately store only continuous, musically safe controls. Engine
 * identity, transport, MIDI routing, voice allocation and discrete modes are
 * never morphed. Two scenes for four tracks cost 544 bytes of static RAM.
 * Capture/morph are main-loop operations; publication is protected from the
 * audio ISR with the same guard used by motion.c.
 */
#define SCENE_PARAMS 34u
static const uint8_t scene_param[SCENE_PARAMS] = {
    P_LEVEL, P_ATK, P_DEC, P_SUS, P_REL,
    P_ED_FLT, P_ED_PIT, P_ED_SHP,
    P_LRATE, P_LFADE, P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP,
    P_DIST, P_CHOR, P_DLY, P_REV, P_GLIDE, P_PAN, P_DETUNE, P_SPRD,
    P_IA, P_IB, P_IC, P_IMIX,
    P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7
};
_Static_assert(NELEM(scene_param) == SCENE_PARAMS, "scene parameter schema");
static int16_t scene_value[2][NTRK][SCENE_PARAMS];
static uint8_t scene_valid[2];
static uint8_t scene_mix;

/* Scene A = 0, scene B = 1. Returns 0 on success, 1 for invalid scene. */
static int scene_capture(uint32_t which)
{
    uint32_t f, t, p;
    if (which > 1u) return 1;
    f = motion_guard();
    for (t = 0; t < NTRK; t++)
        for (p = 0; p < SCENE_PARAMS; p++)
            scene_value[which][t][p] = trk[t].p[scene_param[p]];
    scene_valid[which] = 1u;
    motion_unguard(f);
    return 0;
}

/* 0..127: A..B. Missing scenes are never silently treated as valid captures. */
static int scene_morph(uint32_t amount)
{
    uint32_t f, t, p;
    if (amount > 127u || !scene_valid[0] || !scene_valid[1]) return 1;
    f = motion_guard();
    for (t = 0; t < NTRK; t++) {
        track_t *q = &trk[t];
        for (p = 0; p < SCENE_PARAMS; p++) {
            uint32_t id = scene_param[p];
            const param_desc_t *d = track_desc(q, id);
            int32_t a = scene_value[0][t][p], b = scene_value[1][t][p];
            int32_t delta = (b - a) * (int32_t)amount;
            int32_t v = a + (delta >= 0 ? (delta + 63) / 127 : (delta - 63) / 127);
            if (d) v = clamp(v, d->min, d->max);
            q->p[id] = (int16_t)v;
        }
    }
    scene_mix = (uint8_t)amount;
    motion_unguard(f);
    return 0;
}
static uint32_t scene_morph_value(void) { return scene_mix; }
static int scene_is_valid(uint32_t which) { return which < 2u && scene_valid[which]; }
