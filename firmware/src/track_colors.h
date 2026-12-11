/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB track identity palette.
 * RGB565 values are for the FM-1 LCD (COLMOD 0x55).
 * Applied to MIXER, HOME lanes, melodic piano-roll notes, drum-grid lanes and per-track EQ identity.
 */
#ifndef ASL_TRACK_COLORS_H
#define ASL_TRACK_COLORS_H

#include <stdint.h>

/* Tracks 1-4 are active in the current four-part firmware; tracks 5-11 are
 * reserved for the agreed eleven-track architecture. The palette alone does
 * not expand the audio engine's current four-part limit. */
#define ASL_TRACK_COUNT 11u

static const uint16_t ASL_TRACK_COLOR_RGB565[ASL_TRACK_COUNT] = {
    0xE28Au, /* T1 red    #E65353 */
    0xE507u, /* T2 amber  #E6A23C */
    0x3D4Fu, /* T3 green  #39A879 */
    0x447Bu, /* T4 blue   #438DDB */
    0xA3DAu, /* T5 violet #A678D4 */
    0x35F8u, /* T6 cyan   #36BFC4 */
    0xDB53u, /* T7 pink   #D96A9B */
    0xA5C9u, /* T8 lime   #A5B84A */
    0xB34Au, /* T9 rust   #B65A3C */
    0x5B6Du, /* T10 indigo #596CC2 */
    0x9B32u  /* T11 olive  #9AAE4A */
};

static inline uint16_t asl_track_color(uint32_t track)
{
    return ASL_TRACK_COLOR_RGB565[track < ASL_TRACK_COUNT ? track : 0u];
}

#endif /* ASL_TRACK_COLORS_H */
