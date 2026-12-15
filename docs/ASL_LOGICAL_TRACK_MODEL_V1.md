# ASH SYNTH LAB — Logical Track Model v1 (engineering specification)

Status: implementation contract for Phase A1. This file defines the smallest safe boundary between musical tracks and audio render parts. It is not a claim that the firmware already implements eleven tracks.

## Product invariant

- `ASL_NTRACK = 11`: eleven persistent musical identities.
- `NPART = 4` remains the current hardware render-part limit until Phase A2 proves another value safe.
- `NVOICE = 8` remains the shared sounding-voice limit for the first multitrack implementation.
- `NSTEP = 64` remains the maximum pattern length.
- A logical track must never be treated as an audio part merely because both currently have an index.

## Ownership model

Each logical track owns persistent musical state:
- engine family and patch identity (factory/user/FM6 reference);
- 64 step events and per-pattern length/division/swing/gate;
- MIDI channel, input/output enable, transpose and note ownership identity;
- level, pan, mute/solo and send/insert assignments;
- four independent EQ gains;
- automation lane ownership and per-track probability/ratchet/microtiming state.

The audio runtime owns only transient state:
- a render-slot assignment (or no slot);
- active envelopes/oscillators and sounding voice references;
- engine scratch allocation and tail lifetime;
- transient note queues and DSP state.

No pointer into a logical track's persistent record may be retained by an audio ISR after a slot reassignment. Runtime slots must bind to a stable logical track ID plus a generation counter; stale note-off, automation or tail events are discarded when the generation no longer matches.

## Scheduling contract

1. The transport advances all enabled logical tracks from one clock, whether or not a track currently owns a render slot.
2. A track's sequence events are generated against its own 64-step timeline and track-local swing/microtiming.
3. Events are admitted to a bounded runtime-slot scheduler. If no compatible slot is available, the policy is deterministic and visible: MIDI events still emit; internal audio may be voice-stolen or deferred only under an explicitly tested policy. A track must not silently stop its sequencer.
4. A slot cannot be reassigned until its old voices are released or explicitly killed and its engine tail policy has completed.
5. The first implementation keeps eight total sounding voices. Voice priority is based on explicit track priority plus age, never array index accidents.
6. Per-track EQ follows the logical track through slot reassignment. EQ state is not stored inside an engine slot.

## Persistence contract

Do not enlarge FUN10. Preserve FUN1–FUN10 readers byte-for-byte.

The next format must be chunked/versioned:
- project header: magic, major/minor version, logical track count, flags, total byte length, checksum;
- one independently checksummed track chunk per logical track;
- separate song/chain and global chunks;
- unknown optional chunks skipped by length, unknown mandatory chunks rejected safely;
- a four-track legacy project maps losslessly to logical tracks 1–4; tracks 5–11 initialize to documented defaults;
- save is transactional: write new chunks to an unused journal/sector set, verify all checksums, then atomically publish the new project generation. Never erase the only valid previous project before the new generation verifies.

The exact chunk byte budget and flash-sector placement are intentionally not fixed until the sector map and backup/recovery paths are audited. A guessed format size is not an acceptable storage design.

## Required A1 host tests

- All eleven track IDs have independent patterns, engine IDs, patch IDs, MIDI channels, EQ and mixer state.
- Editing track 11 cannot mutate track 1 (and vice versa).
- Track selection and serialization reject IDs outside 0..10 without wraparound.
- 64-step boundaries, empty tracks and maximum event density round-trip.
- Four-track legacy import preserves all original track data and creates seven clean tracks.
- Checksum/truncation/unknown-chunk failures preserve the previous project generation.

## Required A2 resource tests

- Record exact `sizeof` and alignment of persistent records and transient runtime slots.
- Prove two logical tracks selecting the same engine never share mutable DSP memory while sounding.
- Prove slot exhaustion has deterministic behavior and no allocation occurs in the audio ISR.
- Worst-case 11-track scheduler, automation, MIDI clock, note-off and voice-steal load must fit measured target budgets.

## Explicit non-goals

This model does not promise eleven simultaneous independent DSP engines on the FM-1. Eleven independent musical tracks are the target; the number of concurrently rendered engine instances is a separate, measured hardware constraint.
