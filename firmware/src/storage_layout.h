/* SPDX-License-Identifier: GPL-3.0-only
 * Shared SPI-NOR storage geometry. Keep project format sizing and the host
 * project tests in sync with the firmware storage backend. */
#ifndef FELUCCA_STORAGE_LAYOUT_H
#define FELUCCA_STORAGE_LAYOUT_H

#define ST_SECTOR 4096u
#define ST_PAYLOAD_OFF 256u
#define ST_PAYLOAD_MAX (ST_SECTOR - ST_PAYLOAD_OFF)

/* Four project slots, each with two A/B copies. The first sector of each copy
 * remains at 0x97000..0x9EFFF; two continuation sectors per copy live here. */
#define ST_PROJECT_EXT_BASE 0xE8000u
#define ST_PROJECT_EXT_SECTORS 4u
#define ST_PROJECT_PAYLOAD_MAX (ST_PAYLOAD_MAX + 2u * ST_SECTOR)
#if defined(FELUCCA_TRACKS) && FELUCCA_TRACKS > 4
#define ST_BUFFER_MAX ST_PROJECT_PAYLOAD_MAX
#else
#define ST_BUFFER_MAX 256u
#endif

_Static_assert(ST_PROJECT_EXT_BASE + 4u * ST_PROJECT_EXT_SECTORS * ST_SECTOR == 0xF8000u,
               "expanded project storage ends before autosave extension");
_Static_assert(0xF8000u + 4u * ST_SECTOR == 0xFC000u,
               "expanded autosave storage ends before settings sector A");

#endif
