#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Reference model for ASL's 8/11-track global voice allocator.

This is deliberately a host-side design test, not firmware integration. It
proves the reservation/stealing policy before the engine ABI is changed.
"""
from dataclasses import dataclass
import unittest


@dataclass
class Voice:
    track: int
    note: int
    priority: int
    age: int
    released: bool = False


class VoicePool:
    def __init__(self, tracks: int, budget: int):
        if not 1 <= tracks <= 11:
            raise ValueError("track count must be 1..11")
        if budget < tracks:
            raise ValueError("global voice budget must reserve one voice per track")
        self.tracks = tracks
        self.budget = budget
        self.voices = [None] * budget
        self.clock = 0

    def _live_count(self, track):
        return sum(v is not None and v.track == track and not v.released
                   for v in self.voices)

    def _victim(self, requesting_track):
        # Release tails are always cheaper to reclaim than held notes.
        released = [(v.age, i) for i, v in enumerate(self.voices)
                    if v is not None and v.released]
        if released:
            return min(released)[1]

        # A held voice may be stolen only when its owner retains another
        # sounding voice. This is the one-voice-per-active-track guarantee.
        overflow = []
        for i, voice in enumerate(self.voices):
            if voice is not None and self._live_count(voice.track) > 1:
                overflow.append((voice.priority, voice.age, i))
        if overflow:
            return min(overflow)[2]

        # Last resort: replace the requesting track's own oldest held note.
        # Never take another track's sole reservation and never exceed budget.
        own = [(v.age, i) for i, v in enumerate(self.voices)
               if v is not None and v.track == requesting_track]
        return min(own)[1] if own else None

    def note_on(self, track, note, priority=64):
        if not 0 <= track < self.tracks:
            raise ValueError("invalid track")
        if not 0 <= priority <= 127:
            raise ValueError("priority must be 0..127")
        try:
            slot = self.voices.index(None)
        except ValueError:
            slot = self._victim(track)
        if slot is None:
            return None
        self.clock += 1
        self.voices[slot] = Voice(track, note, priority, self.clock)
        self._check_invariants()
        return slot

    def note_off(self, track, note):
        matches = [(v.age, i) for i, v in enumerate(self.voices)
                   if v is not None and v.track == track and v.note == note
                   and not v.released]
        if not matches:
            return False
        _, slot = max(matches)
        self.voices[slot].released = True
        self._check_invariants()
        return True

    def _check_invariants(self):
        assert len(self.voices) == self.budget
        assert all(v is None or 0 <= v.track < self.tracks
                   for v in self.voices)
        live_tracks = {v.track for v in self.voices
                       if v is not None and not v.released}
        assert len(live_tracks) <= self.tracks
        assert sum(v is not None and not v.released for v in self.voices) <= self.budget


class MultitrackVoiceAllocatorTests(unittest.TestCase):
    def fill_reserved_voices(self, tracks):
        pool = VoicePool(tracks, tracks)
        for track in range(tracks):
            self.assertIsNotNone(pool.note_on(track, 60 + track))
        self.assertEqual({v.track for v in pool.voices if v}, set(range(tracks)))
        return pool

    def test_eight_tracks_each_get_a_voice(self):
        pool = self.fill_reserved_voices(8)
        self.assertEqual([pool._live_count(t) for t in range(8)], [1] * 8)
        self.assertIsNotNone(pool.note_on(0, 100))
        self.assertEqual(pool._live_count(0), 1)

    def test_eleven_tracks_each_get_a_voice(self):
        pool = self.fill_reserved_voices(11)
        self.assertEqual([pool._live_count(t) for t in range(11)], [1] * 11)
        self.assertIsNotNone(pool.note_on(10, 100))
        self.assertEqual(pool._live_count(10), 1)

    def test_extra_polyphony_cannot_steal_another_tracks_reservation(self):
        pool = VoicePool(11, 16)
        for track in range(11):
            self.assertIsNotNone(pool.note_on(track, 40 + track))
        for note in range(5):
            self.assertIsNotNone(pool.note_on(0, 80 + note, priority=90))
        self.assertEqual(pool._live_count(0), 6)
        for track in range(1, 11):
            self.assertEqual(pool._live_count(track), 1)
        # One more note can reclaim an overflow voice, never a reserved voice.
        pool.note_on(10, 110, priority=100)
        self.assertEqual(pool._live_count(10), 2)
        for track in range(1, 10):
            self.assertEqual(pool._live_count(track), 1)

    def test_released_tail_is_stolen_before_held_notes(self):
        pool = VoicePool(8, 8)
        for track in range(8):
            pool.note_on(track, 50 + track)
        pool.note_off(3, 53)
        pool.note_on(0, 90)
        self.assertEqual(pool._live_count(3), 0)
        for track in (1, 2, 4, 5, 6, 7):
            self.assertEqual(pool._live_count(track), 1)

    def test_low_priority_overflow_is_stolen_first(self):
        pool = VoicePool(8, 10)
        for track in range(8):
            pool.note_on(track, 40 + track)
        low = pool.note_on(0, 90, priority=5)
        high = pool.note_on(1, 91, priority=120)
        self.assertIsNotNone(low)
        self.assertIsNotNone(high)
        pool.note_on(7, 100, priority=100)
        self.assertEqual(pool._live_count(0), 1)
        self.assertEqual(pool._live_count(1), 2)
        for track in (2, 3, 4, 5, 6):
            self.assertEqual(pool._live_count(track), 1)
        self.assertEqual(pool._live_count(7), 2)

    def test_note_off_releases_latest_matching_note(self):
        pool = VoicePool(8, 10)
        first = pool.note_on(0, 60)
        second = pool.note_on(0, 60)
        self.assertNotEqual(first, second)
        self.assertTrue(pool.note_off(0, 60))
        self.assertEqual(pool._live_count(0), 1)
        self.assertTrue(pool.note_off(0, 60))
        self.assertEqual(pool._live_count(0), 0)
        self.assertFalse(pool.note_off(0, 60))

    def test_invalid_budget_and_track_are_rejected(self):
        with self.assertRaises(ValueError):
            VoicePool(11, 10)
        pool = VoicePool(8, 8)
        with self.assertRaises(ValueError):
            pool.note_on(8, 60)


if __name__ == "__main__":
    unittest.main(verbosity=2)
