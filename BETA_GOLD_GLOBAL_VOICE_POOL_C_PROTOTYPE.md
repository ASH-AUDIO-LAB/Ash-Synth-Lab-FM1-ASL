# ASL global voice pool — C prototype

Status: host-tested prototype; **not yet integrated into the audio engine**.

This prototype replaces the Python-only allocator reference with a small C implementation so the allocation policy can be exercised in the same language as the firmware before changing the audio engine ABI.

## Contract

- Supports 1–11 logical tracks and a configurable global pool of 1–22 voice slots.
- Rejects configurations with fewer voices than tracks, so every track can retain one sounding voice.
- Allocates a free slot first.
- Reclaims the oldest released tail before held notes.
- When no released tail exists, steals the lowest-priority voice only from a track that owns more than one live voice.
- As a final fallback, a track may replace its own oldest voice; another track's sole live voice is protected.
- Note-off is owner-aware and releases the newest matching repeated note.

## Validation

The C host test covers 8-track and 11-track one-voice reservations, 16-voice overflow, released-tail reclamation, own-track fallback, and invalid configurations. It is compiled with `-Wall -Wextra -Werror`.

## Integration boundary

This is not a claim that the FM-1 firmware now uses this pool. Production integration still requires:
1. replacing `track_t.v[NVOICE]` with a compact per-track voice handle/list;
2. moving mutable `voice_t` objects into a bounded global pool;
3. adapting note-on/off, envelopes, engine render calls, MONO/LEGATO/UNISON, and the second-core handoff;
4. preserving DRUM lane ownership/choke semantics and crossfade tails;
5. profiling worst-case 8/11-track audio deadlines on the actual AC79 target.

No target firmware behavior changes in this prototype commit.
