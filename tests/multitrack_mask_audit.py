#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Static guard: every per-track bitset must represent all eleven ASL tracks."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


def source(path):
    return (ROOT / path).read_text(encoding="utf-8")


class MultitrackMaskAudit(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.core = source("firmware/src/core.h")
        cls.seq = source("firmware/src/seq.c")
        cls.midi = source("firmware/src/midi_control.c")
        cls.learn = source("firmware/src/midi_learn.c")
        cls.editor_learn = source("firmware/src/editor_learn.c")
        cls.ui = source("firmware/src/ui.c")
        cls.input = source("firmware/src/ui_input.c")

    def test_song_record_arm_mask_is_wide(self):
        self.assertIn("uint16_t rec;", self.core)
        self.assertIn("uint16_t bit = (uint16_t)(1u << song.sel);", self.input)
        self.assertIn("song.rec |= bit;", self.input)
        self.assertNotIn("song.rec |= (uint8_t)bit;", self.input)

    def test_step_and_panic_masks_are_wide(self):
        self.assertIn("static volatile uint16_t step_record_mask;", self.seq)
        self.assertIn("static volatile uint16_t panic_req;", self.seq)
        self.assertNotIn("step_record_mask ^= (uint8_t)bit;", self.input)

    def test_midi_ownership_and_activity_masks_are_wide(self):
        self.assertIn("uint16_t targets;", self.midi)
        self.assertIn("ml_track_index(uint32_t i)", self.learn)
        self.assertIn("ml_track_index(i)", self.midi)
        self.assertIn("ml_track_index(i)", self.editor_learn)
        self.assertIn("(song.sel + k) % NTRK", self.ui)
        self.assertIn("(c + NTRK - song.sel) % NTRK", source("firmware/src/ui_graph.c"))
        self.assertIn("if (row >= 4u) return;", source("firmware/src/ui_graph.c"))
        self.assertIn("midi_learn_track_hi[4]", source("firmware/src/favorites.c"))
        self.assertIn("static volatile uint16_t midi_seen;", self.seq)
        self.assertIn("static uint16_t mf_seen;", self.ui)
        self.assertNotIn("c->targets |= (uint8_t)", self.midi)
        self.assertNotIn("midi_seen |= (uint8_t)", self.midi)

    def test_midi_and_arp_iterate_tracks_not_legacy_parts(self):
        self.assertIn("midi_arp_grid[NTRK]", self.seq)
        self.assertIn("for (i = 0; i < NTRK; i++) {\n        uint32_t c = mch_get(i);", self.seq)
        self.assertIn("for (i = 0; i < NTRK; i++) {\n        uint32_t arp_n = clock_mode", self.seq)
        self.assertIn("for (i = 0; i < NTRK; i++)\n        if (mask & (1u << i))", self.midi)

    def test_eleven_track_bits_fit_without_truncation(self):
        mask = sum(1 << track for track in range(11))
        self.assertEqual(mask, 0x07FF)
        self.assertEqual(mask & (1 << 10), 1 << 10)
        self.assertLess(mask, 1 << 16)


if __name__ == "__main__":
    unittest.main(verbosity=2)
