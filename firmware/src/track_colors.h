/* SPDX-License-Identifier: GPL-3.0-only
 * ASH SYNTH LAB track identity palette.
 * RGB565 values are for the FM-1 LCD (COLMOD 0x55).
 * This is a preparation module; UI integration and render tests are still required.
 */
#ifndef ASL_TRACK_COLORS_H
#define ASL_TRACK_COLORS_H

#include <stdint.h>

/* User-approved colours for tracks 1-4; complementary high-contrast colours
 * reserved for tracks 5-8 in the eight-track beta. */
#define ASL_TRACK_COUNT 8u

static const uint16_t ASL_TRACK_COLOR_RGB565[ASL_TRACK_COUNT] = {
    0xE28Au, /* T1 red    #E65353 */
    0xE507u, /* T2 amber  #E6A23C */
    0x3D4Fu, /* T3 green  #39A879 */
    0x447Bu, /* T4 blue   #438DDB */
    0xA3DAu, /* T5 violet #A678D4 */
    0x35F8u, /* T6 cyan   #36BFC4 */
    0xDB53u, /* T7 pink   #D96A9B */
    0xA5C9u  /* T8 lime   #A5B84A */
};

static inline uint16_t asl_track_color(uint32_t track)
{
    return ASL_TRACK_COLOR_RGB565[track < ASL_TRACK_COUNT ? track : 0u];
}

#endif /* ASL_TRACK_COLORS_H */
