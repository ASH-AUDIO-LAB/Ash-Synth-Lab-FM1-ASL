/* SPDX-License-Identifier: GPL-3.0-only
 * ASL Gold: eleven-track compact engine-state allocator regression.
 * Built with -DFELUCCA_TRACKS=11. */
#define main hostsim_main
#include "hostsim.c"
#undef main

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
    eng_mem_reset();

    set_engine(0, ENGI_PHYS);
    set_engine(1, ENGI_GRAIN);
    set_engine(2, ENGI_PHYS);
    if (!eng_mem_claim(&trk[0]) || !eng_mem_claim(&trk[1]) || !eng_mem_claim(&trk[2]))
        return fail("first three large engine blocks were not allocated");
    set_engine(3, ENGI_PHYS);
    if (eng_mem_claim(&trk[3])) return fail("fourth large engine unexpectedly overcommitted the pool");

    /* Moving one large track to a compact engine frees its big block for track four. */
    set_engine(0, ENGI_DRUM);
    if (!eng_mem_claim(&trk[0])) return fail("large-to-compact shrink failed");
    if (!eng_mem_claim(&trk[3])) return fail("freed large block was not reusable");

    for (i = 0; i < 7u; i++) {
        set_engine(i + 4u, compact[i]);
        if (!eng_mem_claim(&trk[i + 4u])) return fail("compact engine slot allocation failed");
    }
    if (!unique_blocks()) return fail("engine tracks overlap or have undersized state blocks");

    set_engine(0, 0u); /* ANALOG: no private state; release its compact block. */
    if (!eng_mem_claim(&trk[0])) return fail("zero-state engine did not release its block");
    set_engine(4, ENGI_PHYS);
    if (eng_mem_claim(&trk[4])) return fail("large engine allocated without a free large block");

    set_engine(1, ENGI_DRUM);
    if (!eng_mem_claim(&trk[1])) return fail("second large-to-compact shrink failed");
    if (!eng_mem_claim(&trk[4])) return fail("second freed large block was not reusable");
    if (!unique_blocks()) return fail("reallocated state blocks overlap");

    puts("PASS: 11 tracks, 3 large + 8 compact engine blocks, refusal and reuse");
    return 0;
}
