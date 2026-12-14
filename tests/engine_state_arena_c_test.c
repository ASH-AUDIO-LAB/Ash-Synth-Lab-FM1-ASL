/* SPDX-License-Identifier: GPL-3.0-only */
/* Host tests for the ASL variable-size engine-state arena planner. */
#include <stdio.h>
#include <string.h>
#include "engine_state_arena.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

int main(void)
{
    asl_engine_arena_t arena;
    asl_engine_arena_t before;
    uint16_t sizes[ASL_ARENA_MAX_TRACKS] = {128u, 2048u, 512u, 4096u, 256u, 768u, 0u, 1024u, 64u, 512u, 128u};
    uint8_t align[ASL_ARENA_MAX_TRACKS] = {8u, 16u, 4u, 16u, 8u, 8u, 1u, 16u, 4u, 8u, 4u};
    uint32_t i;

    memset(&arena, 0xA5, sizeof(arena));
    CHECK(asl_arena_plan(&arena, 12288u, 11u, sizes, align));
    CHECK(asl_arena_valid(&arena));
    CHECK(arena.slot[6].active == 0u);
    for (i = 0; i < 11u; ++i)
        if (sizes[i])
            CHECK((arena.slot[i].offset & (align[i] - 1u)) == 0u);

    before = arena;
    sizes[10] = 9000u;
    CHECK(!asl_arena_plan(&arena, 12288u, 11u, sizes, align));
    CHECK(memcmp(&arena, &before, sizeof(arena)) == 0);

    sizes[10] = 128u;
    align[3] = 3u;
    CHECK(!asl_arena_plan(&arena, 12288u, 11u, sizes, align));
    CHECK(memcmp(&arena, &before, sizeof(arena)) == 0);

    align[3] = 16u;
    sizes[0] = 0u; /* engine switch to an engine with no private scratch state */
    CHECK(asl_arena_plan(&arena, 12288u, 11u, sizes, align));
    CHECK(asl_arena_valid(&arena));
    CHECK(!arena.slot[0].active);
    puts("PASS ASL engine-state arena: 11-track alignment, non-overlap, release and atomic capacity rollback");
    return 0;
}
