/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Engine table (order = PRESETS browsing order and the engine numbers of the editor protocol), the
 * factory patterns (SAVE > PHRASES) and the parts' sounds at power-on. */
#include "../engines/src/dsp.c"   /* Felucca-Engines (MIT): the shared DSP blocks */

/* Engine state is shared by the engine that currently owns a track. The four-track stable build keeps
 * the original fixed regions. ASL Gold uses three large blocks and eight compact blocks, assigned on
 * engine changes; this keeps 11 tracks without reserving the largest engine state eleven times.
 * State is zeroed on a new owner. WHEEL's wheels and GRAIN's random numbers remain outside. */
#if FELUCCA_ADPCM
#define ENG_MEM_PART 13344u    /* ADPCM: its 192 ms echo line, 8 voices and the DSP (13288 B; host pointers 13320) */
#else
#define ENG_MEM_PART 12888u
#endif
#define ENG_MEM_FITS(name, size) _Static_assert((size) <= ENG_MEM_PART, name " state over ENG_MEM_PART")
#if NTRK > NPART
/* Eleven tracks do not each reserve the largest possible engine state. Three large slots cover
 * PHYS / GRAIN / optional ADPCM; compact slots cover DRUM, FM6 and SLICE. A track owns one block
 * for its current engine. If no suitable block is free, the engine change is refused at block
 * boundary and the track keeps its previous engine. */
#define ENG_MEM_SMALL 2032u
#define ENG_MEM_BIG_N 2u
#define ENG_MEM_SMALL_N (NTRK - ENG_MEM_BIG_N)
#define ENG_MEM_NONE 0u
static union { uint64_t align; uint8_t b[ENG_MEM_PART]; } eng_mem_big[ENG_MEM_BIG_N] __attribute__((section(".pool")));
static union { uint64_t align; uint8_t b[ENG_MEM_SMALL]; } eng_mem_small[ENG_MEM_SMALL_N] __attribute__((section(".pool")));
static void *eng_mem_ptr[NTRK];
static uint8_t eng_mem_block[NTRK], eng_mem_owner[NTRK];
static uint8_t eng_mem_big_used[ENG_MEM_BIG_N], eng_mem_small_used[ENG_MEM_SMALL_N];
#define ENG_MEM(p) (eng_mem_ptr[p])
#define ENG_MEM_SMALL_FITS(name, size) _Static_assert((size) <= ENG_MEM_SMALL, name " state over compact engine slot")
static void eng_mem_reset(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        eng_mem_ptr[i] = 0; eng_mem_block[i] = 0; eng_mem_owner[i] = 0;
    }
    for (i = 0; i < ENG_MEM_BIG_N; i++) eng_mem_big_used[i] = 0;
    for (i = 0; i < ENG_MEM_SMALL_N; i++) eng_mem_small_used[i] = 0;
}
static uint32_t eng_mem_block_size(uint32_t b)
{
    return b && b <= ENG_MEM_BIG_N ? ENG_MEM_PART : b > ENG_MEM_BIG_N ? ENG_MEM_SMALL : 0u;
}
static void eng_mem_release(uint32_t p)
{
    uint32_t b = eng_mem_block[p];
    if (b && b <= ENG_MEM_BIG_N) eng_mem_big_used[b - 1u] = 0;
    else if (b > ENG_MEM_BIG_N) eng_mem_small_used[b - ENG_MEM_BIG_N - 1u] = 0;
    eng_mem_block[p] = 0; eng_mem_ptr[p] = 0; eng_mem_owner[p] = 0;
}
static uint32_t eng_mem_find(uint32_t n)
{
    uint32_t i;
    if (n <= ENG_MEM_SMALL)
        for (i = 0; i < ENG_MEM_SMALL_N; i++)
            if (!eng_mem_small_used[i]) return ENG_MEM_BIG_N + i + 1u;
    for (i = 0; i < ENG_MEM_BIG_N; i++)
        if (!eng_mem_big_used[i]) return i + 1u;
    return ENG_MEM_NONE;
}
static void eng_mem_assign(uint32_t p, uint32_t b)
{
    eng_mem_block[p] = (uint8_t)b;
    if (b <= ENG_MEM_BIG_N) {
        eng_mem_big_used[b - 1u] = 1;
        eng_mem_ptr[p] = eng_mem_big[b - 1u].b;
    } else {
        eng_mem_small_used[b - ENG_MEM_BIG_N - 1u] = 1;
        eng_mem_ptr[p] = eng_mem_small[b - ENG_MEM_BIG_N - 1u].b;
    }
}
#else
/* Four-track stable build: preserve its original fixed per-track state layout. */
static union { uint64_t align; uint8_t b[ENG_MEM_PART]; } eng_mem[NTRK] __attribute__((section(".pool")));
static uint8_t eng_mem_owner[NTRK];
#define ENG_MEM(p) ((void *)eng_mem[p].b)
#define ENG_MEM_SMALL ENG_MEM_PART
#define ENG_MEM_SMALL_FITS(name, size) _Static_assert((size) <= ENG_MEM_PART, name " state over ENG_MEM_PART")
#endif

#include "../engines/src/eng_analog.c"   /* Felucca-Engines (MIT): ANALOG LOFI TRIO WHEEL NOISE */
#include "../engines/src/eng_phase.c"   /* Felucca-Engines (MIT): PHASE */
#include "../engines/src/eng_lofi.c"
#include "eng_sample.c"
#include "eng_formant.c"
#include "../engines/src/eng_trio.c"
#include "../engines/src/eng_wheel.c"
#include "eng_grain.c"
#include "eng_phys.c"           /* PHYS: DaisySP physical models (phys_dsp.c, MIT) */
#include "eng_drum.c"           /* DRUM: the 8-lane kit (drum_voice.c) */
#include "../engines/src/eng_noise.c"
#include "eng_fm6.c"            /* FM6: 6-operator FM, msfa ported (fm6_core.c, Apache-2.0) */
#include "fm4_convert.c"        /* DIGITAL's tables, and its sounds -> FM6 */
#if FELUCCA_FM4
#include "eng_digital.c"        /* DIGITAL: four-operator FM (retired; FELUCCA_FM4=1 builds it) */
#endif
#if FELUCCA_SLICE
#include "eng_slice.c"
#endif
#if FELUCCA_ADPCM
#include "eng_adpcm.c"           /* ADPCM: BRR waves and an FIR echo, its DSP ported from snes_spc (adpcm_dsp.c, LGPL-2.1+) */
#endif


/* ASH Volca-Killer: keep Felucca's original analogue presets and add a first bank
 * of dark/hypnotic/acid profiles. This is a preset-only wrapper around the existing
 * ANALOG DSP: no new oscillator code, memory layout or flash format is introduced. */
static const preset_t ASH_ANALOG_PRESETS[] = {
    /* Original Felucca factory presets (kept in their original order). */
    {"SAW LEAD", {0, 12, 64, 0, 90, 30, 10, 64}, {4, 70, 100, 50}, 20, 1, FX(0, 10, 45, 30), PAT(4)},
    {"SOFT PAD", {0, 20, 64, 4, 60, 10, 0, 32}, {80, 90, 110, 95}, 10, 0, FX(0, 60, 20, 70), PAT(5)},
    {"SQR BASS", {1, 0, 0, 0, 50, 70, 40, 64}, {0, 60, 40, 30}, 30, 1, FX(5, 0, 10, 10), PAT(2)},
    {"PWM STR", {4, 8, 40, 0, 75, 20, 0, 48}, {60, 80, 110, 85}, 8, 0, FX(0, 50, 20, 60), PAT(5)},
    {"ACID", {0, 0, 0, 0, 50, 100, 25, 64}, {0, 55, 20, 30}, 48, 1, FX(20, 0, 45, 15), PAT(1)},
    {"SINE KEY", {3, 6, 50, 0, 127, 0, 0, 0}, {2, 80, 30, 70}, 0, 0, FX(0, 30, 25, 40), PAT(6)},
    {"RAVE", {4, 30, 64, 0, 85, 20, 30, 64}, {20, 80, 110, 60}, 10, 1, FX(30, 40, 30, 30), PAT(13)},
    {"SUB BASS", {3, 0, 0, 0, 40, 0, 20, 0}, {0, 60, 100, 20}, 0, 1, FX(0, 0, 0, 10), PAT(8)},
    {"PLUCK", {0, 8, 50, 0, 30, 40, 0, 64}, {0, 88, 0, 60}, 55, 0, FX(0, 20, 50, 30), PAT(3)},
    {"BRASS", {0, 10, 64, 0, 45, 20, 10, 64}, {35, 70, 90, 45}, 40, 0, FX(0, 20, 20, 40), PAT(6)},
    {"WIND", {0, 0, 0, 90, 30, 90, 0, 0}, {60, 90, 60, 80}, 50, 0, FX(0, 30, 30, 70), PAT(5)},
    {"STRINGS", {0, 25, 64, 0, 70, 10, 0, 32}, {70, 90, 115, 90}, 5, 0, FX(0, 60, 20, 70), PAT(5)},
    /* ASH profiles: oscillator / filter / envelope / sends / suggested phrase. */
    {"ASH 303", {0, 0, 0, 0, 50, 105, 35, 64}, {0, 48, 20, 24}, 58, 1, FX(28, 0, 42, 12), PAT(1)},
    {"TRIBE SUB", {3, 0, 0, 0, 36, 20, 12, 32}, {0, 60, 90, 25}, 0, 1, FX(0, 0, 8, 8), PAT(8)},
    {"HYPNO PLS", {1, 3, 12, 0, 70, 60, 22, 64}, {4, 60, 45, 45}, 30, 1, FX(8, 12, 24, 14), PAT(2)},
    {"DARK STAB", {0, 14, 60, 0, 62, 48, 18, 64}, {0, 35, 0, 25}, 50, 0, FX(5, 28, 55, 35), PAT(6)},
    {"RITUAL SY", {5, 32, 80, 0, 84, 38, 25, 64}, {8, 55, 60, 45}, 32, 1, FX(15, 20, 48, 18), PAT(4)},
    {"SHAMAN PAD", {2, 20, 64, 0, 55, 24, 0, 48}, {70, 90, 105, 85}, 15, 0, FX(0, 58, 26, 70), PAT(5)},
    {"GRIT SUB", {6, 5, 90, 0, 45, 85, 55, 48}, {0, 42, 28, 20}, 52, 1, FX(30, 0, 18, 8), PAT(2)},
    {"GLASS PLK", {3, 10, 48, 0, 80, 20, 8, 64}, {0, 80, 0, 45}, 0, 0, FX(0, 22, 38, 28), PAT(3)},
    /* Original ASH Gold artist-reference patches: broad sonic directions, not copied presets. */
    {"ASH RW DEEP", {3, 2, 8, 0, 34, 24, 8, 42}, {0, 44, 18, 12}, 18, 1, FX(4, 0, 12, 8), PAT(2)},
    {"ASH CHLAR GRV", {0, 3, 24, 0, 48, 76, 28, 58}, {0, 50, 12, 18}, 42, 1, FX(18, 0, 20, 8), PAT(4)},
    {"ASH SETAOC TXT", {5, 18, 72, 12, 42, 38, 36, 64}, {6, 48, 22, 30}, 28, 1, FX(12, 18, 30, 18), PAT(6)},
    {"ASH YANA PERC", {4, 8, 56, 22, 58, 52, 18, 72}, {2, 54, 28, 34}, 36, 1, FX(8, 10, 28, 16), PAT(7)},
    {"ASH F666 RAW", {6, 24, 92, 0, 38, 92, 64, 54}, {0, 36, 12, 18}, 60, 1, FX(34, 0, 16, 6), PAT(1)},
};

/* Same ANALOG synthesis engine and controls, with the combined Felucca + ASH preset list. */
static const engine_t ASH_ANALOG = {
    .name = "ANALOG",
    .page_title = {"OSC", "FLT"},
    .edit = {
        {"WAVE", F_ENUM, 0, 6, 0, N_ANALOG_WAVE, 0},
        {"DTN", F_INT, 0, 127, 10, 0, "ct"},
        {"MIX", F_PCT, 0, 127, 64, 0, 0},
        {"NOIS", F_PCT, 0, 127, 0, 0, 0},
        {"CUT", F_CUTOFF, 0, 127, 90, 0, 0},
        {"RES", F_PCT, 0, 127, 30, 0, 0},
        {"DRV", F_PCT, 0, 127, 0, 0, 0},
        {"KTR", F_PCT, 0, 127, 64, 0, 0},
    },
    .presets = ASH_ANALOG_PRESETS,
    .npresets = NELEM(ASH_ANALOG_PRESETS),
    .knob = {P_E4, P_E5, P_ATK, P_REL},
    .keep = 0x03,
    .note_on = analog_note_on,
    .render = analog_render,
    .desc = analog_desc,
};


/* ASH banks for TRIO, PHASE and LOFI. Preset-only wrappers: the original DSP,
 * parameter pages and voice state remain unchanged. */
static const preset_t ASH_TRIO_PRESETS[] = {
    {"FAT BASS", {0, 0, -12, 9, 0, 62, 45, 64}, {0, 62, 60, 25}, 40, 1, FX(10, 0, 10, 10), PAT(2)},
    {"ARP LEAD", {2, 12, 0, 4, 0, 88, 25, 32}, {0, 60, 90, 30}, 8, 0, FX(0, 0, 35, 20), PAT(13)},
    {"SYNC LEAD", {9, 9, 0, 0, 0, 82, 30, 64}, {2, 70, 100, 40}, 18, 1, FX(0, 10, 40, 25), PAT(4)},
    {"RING BELL", {13, 0, 18, 6, 1, 96, 30, 64}, {0, 92, 0, 80}, 0, 0, FX(0, 20, 35, 55), PAT(7)},
    {"CHIP CHOIR", {1, 0, 12, 7, 1, 62, 95, 40}, {70, 90, 110, 85}, 30, 0, FX(0, 50, 20, 65), PAT(5)},
    {"ASH SUB", {0, 0, -12, 0, 0, 48, 30, 64}, {0, 48, 80, 18}, 24, 1, FX(18, 0, 8, 5), PAT(8)},
    {"TRIBE", {9, 7, -12, 5, 0, 76, 38, 64}, {0, 54, 35, 22}, 28, 1, FX(22, 8, 20, 8), PAT(2)},
    {"DARK STB", {13, 0, 12, 4, 1, 88, 44, 64}, {0, 32, 0, 28}, 18, 0, FX(8, 18, 42, 24), PAT(6)},
    {"IRON", {9, 12, 0, 8, 0, 70, 66, 64}, {0, 58, 25, 18}, 35, 1, FX(30, 0, 12, 5), PAT(4)},
    /* ASH Gold additions: original hypnotic bass, groove and metallic voices. */
    {"ASH WISE SUB", {0, 0, -12, 2, 0, 42, 18, 64}, {0, 44, 72, 18}, 18, 1, FX(8, 0, 12, 6), PAT(8)},
    {"ASH GRV PLS", {9, 5, -12, 4, 0, 68, 34, 72}, {0, 52, 28, 22}, 30, 1, FX(18, 6, 18, 8), PAT(2)},
    {"ASH METAL", {13, 12, 7, 9, 1, 76, 58, 48}, {0, 58, 18, 24}, 42, 1, FX(24, 10, 22, 12), PAT(4)},
    {"ASH RITUAL", {5, 7, -5, 3, 2, 58, 24, 90}, {8, 70, 38, 42}, 24, 0, FX(12, 22, 36, 28), PAT(7)},
    {"RITUAL", {13, 0, -12, 10, 1, 92, 34, 64}, {2, 78, 20, 60}, 12, 0, FX(12, 28, 34, 50), PAT(7)},
};
static const engine_t ASH_TRIO = {
    .name = "TRIO", .page_title = {"OSC", "TONE"},
    .edit = {
        {"WAVE", F_ENUM, 0, 15, 0, N_TRIO_WAVE, 0},
        {"INT2", F_SEMI, -24, 24, 0, 0, 0},
        {"INT3", F_SEMI, -24, 24, -12, 0, 0},
        {"DTN", F_INT, 0, 50, 6, 0, "ct"},
        {"MODE", F_ENUM, 0, 3, 0, N_TRIO_MODE, 0},
        {"CUT", F_CUTOFF, 0, 127, 80, 0, 0},
        {"RES", F_PCT, 0, 127, 40, 0, 0},
        {"PW", F_PCT, 0, 127, 64, 0, 0},
    },
    .presets = ASH_TRIO_PRESETS, .npresets = NELEM(ASH_TRIO_PRESETS),
    .keep = 0x03, .note_on = trio_note_on, .render = trio_render,
    .knob = {P_E5, P_E6, P_E7, P_E1},
};

static const preset_t ASH_PHASE_PRESETS[] = {
    {"BRASS", {0, 0, 30, 90, 0, 0, 0, 0}, {8, 70, 90, 40}, 0, 0, FX(0, 20, 20, 40), PAT(6)},
    {"ORGAN", {3, 0, 40, 0, 0, 0, 0, 0}, {0, 127, 127, 30}, 0, 0, FX(0, 40, 0, 30), PAT(6)},
    {"STRING", {0, 4, 50, 40, 12, 0, 0, 0}, {40, 90, 100, 70}, 0, 0, FX(0, 50, 20, 60), PAT(5)},
    {"RESO", {5, 0, 60, 60, 0, 0, 0, 0}, {0, 70, 30, 60}, 0, 0, FX(0, 0, 40, 40), PAT(1)},
    {"BELL", {6, 0, 80, 50, 0, 0, 0, 0}, {0, 95, 0, 90}, 0, 0, FX(0, 0, 30, 70), PAT(7)},
    {"WIRE", {4, 7, 70, 40, 7, 0, 0, 0}, {10, 80, 80, 60}, 0, 0, FX(15, 30, 30, 40), PAT(4)},
    {"ASH STB", {5, 0, 72, 18, 0, 0, 12, 20}, {0, 38, 0, 28}, 0, 1, FX(8, 12, 28, 20), PAT(6)},
    {"METAL", {6, 4, 96, 32, 8, 1, 18, 44}, {0, 52, 0, 35}, 0, 1, FX(22, 8, 20, 12), PAT(4)},
    {"HYPNO", {5, 7, 62, 24, 4, 0, 24, 18}, {4, 66, 30, 42}, 0, 1, FX(12, 18, 38, 24), PAT(1)},
    /* ASH Gold additions: evolving drones, hard pulses and dark metallic textures. */
    {"ASH DUSK", {5, 2, 68, 22, 6, 0, 18, 12}, {0, 48, 0, 26}, 0, 1, FX(8, 18, 32, 20), PAT(6)},
    {"ASH PULSE", {4, 1, 82, 12, 3, 1, 32, 28}, {0, 42, 0, 18}, 0, 1, FX(18, 4, 22, 10), PAT(4)},
    {"ASH DRONE", {7, 6, 96, 72, 14, 1, 42, 62}, {20, 76, 22, 58}, 0, 0, FX(10, 36, 44, 54), PAT(5)},
    {"ASH SHARD", {6, 3, 88, 36, 8, 0, 26, 48}, {0, 54, 0, 34}, 0, 1, FX(26, 12, 28, 16), PAT(1)},
    {"RITUAL", {7, 4, 88, 56, 16, 1, 36, 54}, {12, 72, 45, 65}, 0, 0, FX(18, 32, 42, 60), PAT(7)},
};
static const engine_t ASH_PHASE = {
    .name = "PHASE", .page_title = {"PHS", "LINE"},
    .edit = {
        {"WAVE", F_ENUM, 0, 7, 0, N_PD_WAVE, 0},
        {"WAVE2", F_ENUM, 0, 8, 0, N_PD_WAVE2, 0},
        {"DCW", F_PCT, 0, 127, 60, 0, 0},
        {"ENV", F_PCT, 0, 127, 64, 0, 0},
        {"DTN", F_INT, 0, 127, 0, 0, "ct"},
        {"LINE", F_ENUM, 0, 1, 0, N_PD_LINE, 0},
        {"SUB", F_PCT, 0, 127, 0, 0, 0},
        {"FOLD", F_PCT, 0, 127, 0, 0, 0},
    },
    .presets = ASH_PHASE_PRESETS, .npresets = NELEM(ASH_PHASE_PRESETS),
    .note_on = phase_note_on, .render = phase_render, .keep = 0x30,
    .knob = {P_E2, P_E3, P_E4, P_REL},
};

static const preset_t ASH_LOFI_PRESETS[] = {
    {"PULSE LD", {0, 0, 32, 0, 0, 20, 0, 127}, {0, 60, 90, 30}, 0, 1, FX(0, 0, 40, 20), PAT(4)},
    {"WAVE BS", {1, 1, 0, 0, 0, 0, 0, 90}, {0, 50, 70, 20}, 0, 1, FX(0, 0, 10, 0), PAT(2)},
    {"ARP 8BIT", {2, 0, 96, 0, 0, 0, 2, 110}, {0, 60, 80, 40}, 0, 0, FX(0, 0, 30, 20), PAT(13)},
    {"WAVE LD", {0, 4, 92, 0, 0, 18, 0, 110}, {0, 70, 90, 30}, 0, 1, FX(0, 0, 40, 25), PAT(3)},
    {"STEP LD", {4, 0, 40, 34, 0, 16, 0, 127}, {0, 64, 127, 55}, 0, 1, FX(0, 0, 40, 20), PAT(4)},
    {"ASH CHIP", {2, 3, 78, 18, 12, 22, 1, 112}, {0, 52, 72, 24}, 0, 1, FX(12, 0, 22, 8), PAT(2)},
    {"DUST", {4, 1, 48, 42, 26, 34, 0, 96}, {0, 70, 35, 48}, 0, 1, FX(18, 12, 28, 18), PAT(4)},
    {"BROKEN", {3, 4, 112, 0, 30, 46, 3, 100}, {0, 38, 0, 22}, 0, 0, FX(8, 24, 44, 30), PAT(13)},
    {"TUNNEL", {1, 2, 64, 56, 18, 58, 2, 88}, {8, 62, 42, 54}, 0, 0, FX(10, 18, 36, 48), PAT(5)},
    /* ASH Gold additions: noisy, broken and percussive step-sequencer colours. */
    {"ASH GHOST", {1, 3, 72, 48, 18, 34, 0, 88}, {0, 58, 32, 38}, 0, 1, FX(8, 18, 32, 22), PAT(5)},
    {"ASH CRUSH", {4, 2, 104, 72, 44, 20, 0, 96}, {0, 42, 18, 20}, 0, 1, FX(22, 0, 18, 8), PAT(13)},
    {"ASH PERC", {2, 4, 56, 18, 8, 64, 2, 112}, {0, 50, 54, 28}, 0, 1, FX(10, 8, 26, 12), PAT(7)},
    {"ASH ECHO", {3, 1, 88, 34, 24, 48, 1, 92}, {12, 64, 40, 52}, 0, 0, FX(12, 26, 42, 44), PAT(4)},
    {"GRIT", {4, 0, 28, 26, 42, 60, 1, 104}, {0, 46, 18, 18}, 0, 1, FX(26, 0, 14, 8), PAT(1)},
};
static const engine_t ASH_LOFI = {
    .name = "LOFI", .page_title = {"CHIP", "MOTN"},
    .edit = {
        {"CHIP", F_ENUM, 0, 4, 0, N_CHIP, 0},
        {"WAVE", F_ENUM, 0, 4, 0, N_RWAVE, 0},
        {"DUTY", F_INT, 0, 127, 64, 0, 0},
        {"CRSH", F_PCT, 0, 127, 0, 0, 0},
        {"SWP", F_PCT, 0, 127, 0, 0, 0},
        {"VIB", F_PCT, 0, 127, 0, 0, 0},
        {"ARP", F_ENUM, 0, 3, 0, N_RARP, 0},
        {"TONE", F_PCT, 0, 127, 127, 0, 0},
    },
    .presets = ASH_LOFI_PRESETS, .npresets = NELEM(ASH_LOFI_PRESETS),
    .note_on = lofi_note_on, .render = lofi_render,
    .knob = {P_E1, P_E2, P_E3, P_REL}, .keep = 0x11,
    .amp = lofi_amp, .desc = lofi_desc,
};

/* the editor protocol, user presets and projects store these indices: append, never reorder */
static const engine_t *const ENGINES[NENGINES] = {
    &ASH_ANALOG,                 /* 0: Felucca + ASH preset bank */
#if FELUCCA_FM4
    &ENG_DIGITAL,                /* 1 (ENGI_DIGITAL) */
#else
    &ENG_FM4_GONE,               /* 1: reserved (DIGITAL, retired: its sounds convert to FM6, fm4_convert.c) */
#endif
    &ASH_PHASE,                  /* 2 */
    &ASH_LOFI,                   /* 3 */
    &ENG_SAMPLE,                 /* 4 */
    &ENG_FORMANT,                /* 5 VOICE (eng_formant.c: "voice" is a sounding note in voice.c) */
    &ASH_TRIO,                   /* 6 */
    &ENG_WHEEL,                  /* 7 */
    &ENG_GRAIN,                  /* 8 */
    &ENG_PHYS,                   /* 9 (ENGI_PHYS) */
    &ENG_DRUM,                   /* 10 (ENGI_DRUM) */
    &ENG_NOISE,                  /* 11 */
    &ENG_FM6,                    /* 12 (ENGI_FM6) */
#if FELUCCA_SLICE
    &ENG_SLICE,                  /* 13 (FELUCCA_SLICE=0 builds without it) */
#endif
#if FELUCCA_ADPCM
    &ENG_ADPCM,                  /* 14 (ENGI_ADPCM; FELUCCA_ADPCM=0 builds without it) */
#endif
};

/* a track's engine number as an index (the audio paths: a compare, cheaper than % NENGINES; a bad number: 0) */
static inline uint32_t eng_idx(uint32_t e) { return e < NENGINES ? e : 0u; }

/* Track t's engine state is claimed at the block boundary after the old engine fades. A new owner is zeroed;
 * in the compact Gold pool, an engine with no private state releases its block, and a failed large allocation
 * leaves the old owner untouched so voice.c can refuse the engine change safely. */
static int eng_mem_claim(const track_t *t)
{
    uint32_t p = (uint32_t)(t - trk), e, k, n;
    uint32_t *w;
    if (p >= NTRK) return 0;
    e = eng_idx(t->engine);
    n = ENGINES[e]->mem;
#if NTRK > NPART
    {
        uint32_t cur = eng_mem_block[p], b = ENG_MEM_NONE;
        if (!n) { eng_mem_release(p); return 1; }
        if (n > ENG_MEM_PART) return 0;
        if (cur && eng_mem_owner[p] == e + 1u) return 1;
        if (cur && eng_mem_block_size(cur) >= n) {
            /* Reuse a fitting block; a big block may shrink to a free compact one. */
            if (n <= ENG_MEM_SMALL && cur <= ENG_MEM_BIG_N) {
                uint32_t i;
                for (i = 0; i < ENG_MEM_SMALL_N; i++)
                    if (!eng_mem_small_used[i]) { b = ENG_MEM_BIG_N + i + 1u; break; }
            }
            if (!b) {
                w = (uint32_t *)ENG_MEM(p);
                for (k = 0; k < (n + 3u) / 4u; k++) w[k] = 0;
                eng_mem_owner[p] = (uint8_t)(e + 1u);
                return 1;
            }
        } else {
            b = eng_mem_find(n);
            if (!b) return 0;
        }
        eng_mem_release(p);
        eng_mem_assign(p, b);
        w = (uint32_t *)ENG_MEM(p);
        for (k = 0; k < (n + 3u) / 4u; k++) w[k] = 0;
        eng_mem_owner[p] = (uint8_t)(e + 1u);
        return 1;
    }
#else
    if (!n || eng_mem_owner[p] == e + 1u) return 1;
    w = (uint32_t *)ENG_MEM(p);
    for (k = 0; k < (n + 3u) / 4u; k++) w[k] = 0;
    eng_mem_owner[p] = (uint8_t)(e + 1u);
    return 1;
#endif
}

/* the sample source a track's sound plays that has no data (SAMPLE's SET, GRAIN's SRC, SLICE's SRC: an empty or
 * invalid user slot, a set or PIANO this build lacks): its name (it plays a sine: eng_sample.c smp_sine), 0 = none;
 * *code a small number for it (1.., per engine and source) so the UI says it once (ui_input.c sample_notice) */
static uint8_t snd_said[NTRK];   /* per track: the code last said, 0 = none (a project load clears them: said again) */
static const char *snd_missing(const track_t *t, uint32_t *code)
{
    const engine_t *e = ENGINES[eng_idx(t->eng_req)];
    uint32_t si = (uint32_t)t->p[P_E0] % SMP_NALL;
#if FELUCCA_SLICE
    if (e == &ENG_SLICE) {
        si = slc_src_of(t->p);
        *code = 64u + si;
        return slc_get(si) ? 0 : N_SLC_SRC[si];
    }
#endif
    if (e != &ENG_SAMPLE && e != &ENG_GRAIN)
        return 0;
    *code = (e == &ENG_GRAIN ? 32u : 1u) + si % 32u;
    return smp_set_missing(si) ? SMP_ALL_NAMES[si] : 0;
}

/* the order the engines are shown in (PRESETS browsing and its ENG knob, the EDIT layer's keys, the editor's list):
 * engine indices, never DIGITAL's reserved 1 (with FELUCCA_FM4 it follows FM6). The indices stay as they are (the
 * stores and the protocol hold them); only this table orders them */
static const uint8_t ENGINE_ORDER[NENG_SHOWN] = {
    0,                           /* ANALOG */
    12,                          /* FM6 */
#if FELUCCA_FM4
    1,                           /* DIGITAL */
#endif
    2, 3, 4, 5, 6, 7, 8, 9,      /* PHASE LOFI SAMPLE VOICE TRIO WHEEL GRAIN PHYS */
    11,                          /* NOISE */
#if FELUCCA_SLICE
    13,                          /* SLICE */
#endif
    10,                          /* DRUM */
#if FELUCCA_ADPCM
    14,                          /* ADPCM (1.8): last, so the EDIT layer's white keys keep the 13 above (ui_layer.c LY_ENG_KEYS) */
#endif
};

/* the engines one can pick (engine 1 only with FELUCCA_FM4), in ENGINE_ORDER: eng_ok(e), the n-th of them
 * eng_vis(n), e's place among them eng_rank(e), the next / previous one eng_step(e, dir) (wraps) */
static int eng_ok(uint32_t e) { return e < NENGINES && (FELUCCA_FM4 || e != ENGI_DIGITAL); }
static uint32_t eng_vis(uint32_t n) { return ENGINE_ORDER[n % NENG_SHOWN]; }
static uint32_t eng_rank(uint32_t e)
{
    uint32_t n;
    if (!eng_ok(e))
        e = ENGI_FM6;                            /* (DIGITAL without FELUCCA_FM4: its sounds play as FM6) */
    for (n = 0; n < NENG_SHOWN && ENGINE_ORDER[n] != e; n++)
        ;
    return n < NENG_SHOWN ? n : 0u;
}
static uint32_t eng_step(uint32_t e, int32_t dir)
{
    return eng_vis((eng_rank(e % NENGINES) + (dir > 0 ? 1u : NENG_SHOWN - 1u)) % NENG_SHOWN);
}

/* factory sequence patterns: SAVE > PHRASES loads one into the selected track (ui.c pat_load); a preset
 * only suggests one with PAT(n), loading a sound never touches the steps. Absolute notes, loaded as they
 * are (DRUM plays them as GM drums, SLICE as slices; SCL TRANS and OCT transpose): 0 = rest;
 * flags 1 = accent, 2 = slide, 4 = tie (holds the previous note). Names: at most 8 characters */
#define T_ 4
static const struct {
    const char *name;
    uint8_t note[16], flags[16];
} PATTERNS[] = {
    {"ACID", {45, 45, 57, 45, 0, 48, 45, 55, 45, 0, 57, 52, 45, 48, 0, 50},          /* 1 */
     {1, 0, 2, 0, 0, 0, 1, 2, 0, 0, 1, 0, 0, 2, 0, 1}},
    {"OFFBEAT", {0, 36, 0, 36, 0, 36, 0, 48, 0, 36, 0, 36, 0, 39, 0, 43},          /* 2 bass */
     {0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0}},
    {"MELODY", {60, 0, 67, 0, 72, 67, 0, 64, 62, 0, 69, 0, 74, 69, 0, 67},         /* 3 pluck */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    {"LEAD", {72, 0, 0, 74, 0, 0, 76, 0, 79, 0, 76, 0, 74, 0, 0, 0},               /* 4 */
     {1, T_, 0, 2, T_, 0, 0, 0, 1, 0, 2, 0, 0, T_, T_, 0}},
    {"PAD", {60, 0, 0, 0, 0, 0, 0, 0, 57, 0, 0, 0, 55, 0, 0, 0},                   /* 5 long notes */
     {0, T_, T_, T_, T_, T_, T_, 0, 0, T_, T_, 0, 0, T_, T_, 0}},
    {"KEYS", {0, 0, 60, 0, 0, 63, 0, 0, 0, 0, 60, 0, 0, 65, 0, 63},                /* 6 offbeat stabs */
     {0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0}},
    {"BELL", {72, 0, 0, 79, 0, 0, 84, 0, 0, 0, 76, 0, 0, 0, 0, 0},                 /* 7 sparse */
     {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"SUB", {36, 0, 0, 0, 0, 0, 0, 36, 0, 0, 34, 0, 0, 0, 0, 0},                   /* 8 low, held */
     {1, T_, T_, T_, 0, 0, 0, 0, 0, 0, 0, T_, T_, T_, 0, 0}},
    /* SLICE (eng_slice.c): note = C4 + slice */
    {"CHOP", {60, 61, 62, 67, 64, 65, 60, 69, 68, 70, 62, 67, 72, 72, 74, 64},     /* 9 16 slices re-ordered */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}},
    {"STUTTER", {60, 60, 61, 61, 62, 0, 63, 63, 64, 65, 65, 0, 66, 66, 66, 67},    /* 10 8 slices, repeats */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}},
    {"SLICES", {60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75},   /* 11 in order */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    /* DRUM (General MIDI: 36 kick, 38 snare, 42 closed / 46 open hi-hat) */
    {"BEAT", {36, 42, 42, 42, 38, 42, 36, 42, 36, 42, 42, 36, 38, 42, 46, 42},     /* 12 */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    /* 16ths up a C minor arpeggio, twice: the line the ARP presets (RAVE, ARP 8BIT, ARP LEAD) suggest
     * now that the arpeggiator is the track's and a preset no longer switches it on */
    {"ARP", {48, 51, 55, 60, 63, 67, 72, 75, 48, 51, 55, 60, 63, 67, 72, 75},       /* 13 */
     {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0}},
};
#undef T_
#define NPATTERNS (sizeof PATTERNS / sizeof PATTERNS[0])

/* the parts at power-on (engine, preset, PATTERNS[n - 1] in the sequencer, 0 = empty: all are): bass, pad, lead, drums */
static const uint8_t TRK_DEF[NPART][3] = {{0, 4, 0}, {ENGI_FM6, 4, 0}, {3, 0, 0}, {ENGI_DRUM, 0, 0}}; /* ANALOG ACID,
                                                                       * FM6 PAD (was DIGITAL PAD), LOFI PULSE LD, DRUM KIT */
static uint32_t trk_def_engine(uint32_t i) { return TRK_DEF[i % NPART][0]; }
