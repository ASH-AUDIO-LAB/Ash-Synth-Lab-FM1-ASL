/* SPDX-License-Identifier: GPL-3.0-only
 * ASL Gold: eleven-track compact engine-state allocator regression.
 * Built with -DFELUCCA_TRACKS=11. */
#define main hostsim_main
#include "hostsim.c"
#undef main
#define PROJ_HOST 1
#include "../firmware/src/project.c"
#include "../firmware/src/project_gold.c"

static int fail(const char *s)
{
    fprintf(stderr, "track11: %s\n", s);
    return 1;
}
static void set_engine(uint32_t p, uint32_t e)
{
    trk[p].engine = (uint8_t)e;
    trk[p].eng_req = (uint8_t)e;
}
static int unique_blocks(void)
{
    uint32_t i, j;
    for (i = 0; i < NTRK; i++) {
        if (!ENGINES[trk[i].engine]->mem) continue;
        if (!ENG_MEM(i)) return 0;
        if (eng_mem_block_size(eng_mem_block[i]) < ENGINES[trk[i].engine]->mem) return 0;
        for (j = i + 1u; j < NTRK; j++)
            if (ENG_MEM(j) && ENG_MEM(i) == ENG_MEM(j)) return 0;
    }
    return 1;
}
int main(void)
{
    uint32_t i;
    static const uint8_t compact[7] = {ENGI_DRUM, ENGI_FM6, ENGI_SLICE, ENGI_DRUM,
                                       ENGI_FM6, ENGI_SLICE, ENGI_DRUM};
    if (NTRK != 11u) return fail("wrong compile-time track count");
    host_tracks_init();
    {
        const uint16_t track11 = (uint16_t)(1u << 10);
        song.rec = track11;
        step_record_mask = track11;
        panic_req = track11;
        midi_seen = track11;
        midi_ch[0].targets = track11;
        chain.rec = track11;
        if (song.rec != track11 || step_record_mask != track11 || panic_req != track11 ||
            midi_seen != track11 || midi_ch[0].targets != track11 || chain.rec != track11)
            return fail("per-track recording, panic or MIDI masks truncate track 11");
        song.rec = step_record_mask = panic_req = midi_seen = midi_ch[0].targets = chain.rec = 0;
    }
    eng_mem_reset();

    set_engine(0, ENGI_PHYS);
    set_engine(1, ENGI_GRAIN);
    if (!eng_mem_claim(&trk[0]) || !eng_mem_claim(&trk[1]))
        return fail("first two large engine blocks were not allocated");
    set_engine(2, ENGI_PHYS);
    if (eng_mem_claim(&trk[2])) return fail("third large engine unexpectedly overcommitted the pool");

    /* Moving one large track to a compact engine frees its big block for track four. */
    set_engine(0, ENGI_DRUM);
    if (!eng_mem_claim(&trk[0])) return fail("large-to-compact shrink failed");
    if (!eng_mem_claim(&trk[2])) return fail("freed large block was not reusable");

    for (i = 0; i < 7u; i++) {
        set_engine(i + 3u, compact[i]);
        if (!eng_mem_claim(&trk[i + 3u])) return fail("compact engine slot allocation failed");
    }
    set_engine(10u, ENGI_DRUM);
    if (!eng_mem_claim(&trk[10])) return fail("ninth compact engine slot allocation failed");
    if (!unique_blocks()) return fail("engine tracks overlap or have undersized state blocks");

    set_engine(0, 0u); /* ANALOG: no private state; release its compact block. */
    if (!eng_mem_claim(&trk[0])) return fail("zero-state engine did not release its block");
    set_engine(3, ENGI_PHYS);
    if (eng_mem_claim(&trk[3])) return fail("large engine allocated without a free large block");

    set_engine(1, ENGI_DRUM);
    if (!eng_mem_claim(&trk[1])) return fail("second large-to-compact shrink failed");
    if (!eng_mem_claim(&trk[3])) return fail("second freed large block was not reusable");
    if (!unique_blocks()) return fail("reallocated state blocks overlap");

    {
        static proj_gold_project_t a, b;
        static proj_gold_store_t wa, wb;
        static project_t runtime;
        uint32_t t, k;
        memset(&a, 0, sizeof a);
        for (k = 0; k < G_COUNT; k++) a.g[k] = GP[k].def;
        a.sel = 10u; a.parts = NTRK; a.phys = PROJ_PHYS;
        a.chain.count = 1u; a.chain.row[0].repeat = 2u;
        for (t = 0; t < NTRK; t++) {
            a.chain.row[0].slot[t] = 0u;
            a.t[t].engine = 0u; a.t[t].preset = (uint8_t)t;
            for (k = 0; k < P_COUNT; k++) a.t[t].p[k] = param_desc_of(0, k)->def;
            /* FUNB must retain per-track INSERT state, not just the legacy four-track FUN10 fields. */
            a.t[t].p[P_ITYPE] = IT_FOLD;
            a.t[t].p[P_IA] = (int16_t)(t * 7u);
            a.t[t].p[P_IB] = (int16_t)(127u - t);
            a.t[t].p[P_IC] = (int16_t)(40u + t);
            a.t[t].p[P_IMIX] = (int16_t)(64u + t);
            for (k = 0; k < NSTEP; k++) a.t[t].step[k].time = ST_REST;
            memcpy(a.fm6[t], FM6_INIT, FM6_PACKED);
            a.mch[t] = 0u;
        }
        a.t[10].step[63] = (step_t){{72, 0, 0, 0}, 1, ST_NOTE, 0, 100, 0, 0};
        a.motion.count = 1u; a.motion.on = (uint16_t)(1u << 10);
        a.motion.event[0] = (motion_event_t){703u, P_LEVEL, 88};
        memcpy(a.name, "ASH GOLD 11", 11u);
        if (!proj_gold_pack(&wa, &a) || !proj_gold_to_runtime(&runtime, &a) ||
            !proj_gold_from_runtime(&b, &runtime))
            return fail("FUNB model/runtime bridge rejected the eleven-track project");
        for (t = 0; t < NTRK; t++)
            if (b.t[t].p[P_ITYPE] != IT_FOLD || b.t[t].p[P_IA] != (int16_t)(t * 7u) ||
                b.t[t].p[P_IB] != (int16_t)(127u - t) || b.t[t].p[P_IC] != (int16_t)(40u + t) ||
                b.t[t].p[P_IMIX] != (int16_t)(64u + t))
                return fail("FUNB lost an independent track INSERT parameter");
        if (!proj_gold_pack(&wb, &b) || memcmp(wa.raw, wb.raw, PROJ_GOLD_MAX_SIZE))
            return fail("FUNB round trip lost track 11, step 64, automation or per-track INSERT state");
        if (!proj_gold_import_runtime(proj_scratch_ptr(), wa.raw, PROJ_GOLD_MAX_SIZE) ||
            !proj_gold_export_runtime(wb.raw, proj_scratch_ptr()) ||
            memcmp(wa.raw, wb.raw, PROJ_GOLD_MAX_SIZE))
            return fail("in-place FUNB project workspace overlay corrupted the saved project");
    }
    puts("PASS: 11 tracks, 2 large + 9 compact engine blocks, refusal and reuse");
    return 0;
}
