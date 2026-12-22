# ASH SYNTH LAB — performance library recipes

**Release scope:** original ASH sound-design collections for FM-1. These are curated performance libraries built from the factory preset banks already present in firmware; they do not claim artist presets, collaborations, endorsements, copied samples or additional factory slots. Every patch name below is an exact existing factory preset name.

## Design brief

The same 12 collections are available as a machine-readable manifest at `assets/libraries/ash_performance_libraries.v1.json`. It records the exact factory engine/preset references, performance notes, all 19 SAMPLE profiles and the modeled kit names. The manifest is a curated index, not yet an on-device import format.

Target sound: dark hypnotic techno, tribal techno and hardgroove. Keep sub information mono/centered, leave kick space, use short envelopes for groove material, and reserve long tails for sparse transitions. Build intensity with arrangement and modulation rather than permanently loud patches.

Artist references are broad directional context only: René Wise (priority reference for hypnotic restraint), Chlär, Setaoc Mas, Yanamaste, Future.666, Mython, Marcal, Zisko, Ignez, Lara and JKS. No artist's sound bank or identity is represented as copied.

## Library 01 — HYPNOTIC FOUNDATION
Purpose: rolling bass, low pulses and restrained tonal movement.
- ANALOG: SUB BASS, TRIBE SUB, GRIT SUB, LOW TIDE
- TRIO: FAT BASS, ASH SUB, GRAVEL SUB, NIGHT PULSE
- FM6: FM BASS, SUB MOD, SUB ORBIT, DARK OPERATOR
- GRAIN: BASS PARTICLE, SUB ATMOS
Performance: keep the fundamental stable; automate filter and decay in small movements. Avoid stacking several sub-heavy parts.

## Library 02 — RENE WISE / DEEP HYPNOSIS
Purpose: minimal, evolving loops with no oversized lead.
- ANALOG: HYPNO PLS, BASALT, IRON VEIL
- PHASE: HYPNO, NARROW PULSE, MIRROR TONE
- TRIO: NIGHT PULSE, STEPPED METAL, HOLLOW DRIVE
- GRAIN: SILT MOTION, PHANTOM BED
Performance: use one repeating tonal voice, one quiet texture and dry percussion. Slow changes should be felt rather than heard as a sweep.

## Library 03 — HARDGROOVE TOOLBOX
Purpose: short stabs, punchy syncopation and fast rhythmic accents.
- ANALOG: DARK STAB, IRON VEIL, ASH 303
- TRIO: PULSE TRIBE, VOLT STAB, PHASE KICK, WARPED TOM
- PHASE: COLD ARC, FRACTURE, RUSTED EDGE
- FM6: IRON BELL, METAL SEQUENCE
Performance: shorten release, use velocity/accent variation, and keep reverb low on the transient layer.

## Library 04 — TRIBAL PERCUSSION
Purpose: tuned drums, hand-drum colors and metallic rhythmic answers.
- PHYS: HAND DRUM, TOMS, TRIBE SKIN, SKIN TOM, RITUAL BELL, STEEL TICK
- TRIO: WARPED TOM, PHASE KICK, TRIBAL ENGINE
- ANALOG: TRIBE SUB
- DRUM kits: STD, 80, 10, 66, 55, 77, DEEP, TIGHT, PERC
Performance: use the DRUM engine's eight modeled lanes and GM map. Layer tuned PHYS hits sparingly; leave kick and snare transients clear.

## Library 05 — INDUSTRIAL / IRON
Purpose: concrete, metallic resonances and controlled aggression.
- PHASE: FRACTURE, RUSTED EDGE, DENSE CIRCUIT, COLD MACHINE
- PHYS: MUTED ANVIL, TUNED SLAB, RINGING PLATE, BASALT BELL
- FM6: IRON BELL, RITUAL METAL, FM PRESSURE
- NOISE: CONCRETE, METAL BREATH
Performance: use short decay for rhythmic hits; longer tails only on occasional fills. Check resonant peaks before raising drive.

## Library 06 — DARK ATMOSPHERES
Purpose: sparse beds, air, drones and transitions.
- GRAIN: DARK DUST, VOID RAIN, PHANTOM BED, EMBER FIELD, SUB ATMOS
- NOISE: DARK AIR, SUB STATIC, DIGITAL FOG, AIR SHAFT
- VOICE: BREATH TEMPLE, VOWEL DRONE, LOW CHANT
- WHEEL: CATHEDRAL, DUST CHORALE
Performance: keep ambience below the rhythmic foreground. Fade or filter layers out before dense drops.

## Library 07 — FORMANT / RITUAL VOICES
Purpose: non-literal vocal-like tones, throat textures and chant drones.
- VOICE: LOW CHANT, BREATH TEMPLE, HOLLOW CHANT, FORMANT KNIFE, GUTTER TALK, SHATTER VOX
- WHEEL: ASH RITUAL, IRON CHOIR, WORN REED
- GRAIN: MICRO RITUAL, RITUAL DUST
Performance: use as tonal punctuation or low-level atmosphere, not as a lead competing with the kick.

## Library 08 — GLASS / COLD CIRCUITS
Purpose: narrow crystalline tones, brittle plucks and cold FM.
- FM6: GLASS FM, GLASS SUB, DARK FM, HOLLOW FM
- PHASE: BLACK PRISM, GLASS NEEDLE, ORBITAL GLASS, SHARD
- ANALOG: GLASS PLK
- PHYS: GLASS CAVITY
Performance: use short notes and moderate level. Add width to upper layers only; keep bass centered.

## Library 09 — TAPE / DEGRADED MACHINES
Purpose: unstable digital timbres, broken tape and lo-fi motion.
- LOFI: TAPE GHOST, ASH MEMORY, BIT ROTOR, TAPE MOTOR, BROKEN TAPE, GLITCH CHOIR
- NOISE: STATIC, IRON RAIN, WIND TUNNEL
- GRAIN: CINDER, FROZEN RUST
Performance: introduce texture in gaps and breakdowns. Avoid filling every bar with noise.

## Library 10 — SEQUENCED PULSES
Purpose: repeating sequences, interlocking pulses and hypnotic rhythmic pitch.
- TRIO: NIGHT PULSE, STEPPED METAL, PULSE TRIBE, RUBBER TONE
- FM6: METAL SEQUENCE, HYPNO EP, TRIBE FM
- PHASE: NARROW PULSE, SUB PHASER
- LOFI: SQUARE TICK, NOISY STEP
Performance: offset phrase lengths and note accents; use rests to make the loop breathe.

## Library 11 — LOW-END / SUB ARCHITECTURE
Purpose: distinct sub roles without masking the kick.
- ANALOG: SUB BASS, GRIT SUB, LOW TIDE
- TRIO: ASH SUB, GRAVEL SUB, BLADE SUB
- FM6: SUB MOD, SUB ORBIT, GLASS SUB
- VOICE: VOCAL SUB
- GRAIN: BASS PARTICLE, SUB ATMOS
Performance: choose one primary sub per arrangement section. Keep competing bass parts higher or shorter; check phase and mono compatibility.

## Library 12 — TRANSITIONS / IMPACTS
Purpose: fills, risers, punctuation and scene changes.
- NOISE: DUST IMPACT, DIGITAL FOG, WIND TUNNEL, WHITE RITUAL
- GRAIN: EMBER FIELD, GLASS SWARM, SHARD FIELD, VOID RAIN
- PHYS: RINGING PLATE, MUTED ANVIL
- PHASE: FRACTURE, COLD ARC
Performance: automate level and filter deliberately; do not let long tails obscure the next downbeat.

## SAMPLE profiles (19)
The firmware exposes these parameter profiles, generated from the repository's credited CC0 PIANO, FLUTE and SAX material: ASH PIANO, DARK PIANO, PIANO DUST, FLUTE AIR, DARK FLUTE, SAX STAB, SAX GRAIN, TRIBE HIT, SUB PIANO, FLUTE RITUAL, SUB SAX, RITUAL SAX, SUB CHANT, SUB PIANO EDGE, PIANO GLASS, FLUTE DUST, FLUTE CUT, SAX IRON and SAX SHADOW. They are variations of existing source recordings, not 19 new recordings.

## Drum programming palette
The DRUM engine is a modeled eight-lane instrument: kick, snare, clap, closed hat, open hat, tom, rim and bell. The named kits are STD, 80, 10, 66, 55, 77, DEEP, TIGHT and PERC. These are modeled kits, not additional WAV sample packs. The engine's GM note map supports external MIDI drum patterns; the TR-8 can remain the external clock/drum partner.

## Build and verification contract
- The 240 synth patches remain the ten 24-preset factory banks.
- The 19 SAMPLE profiles remain data-driven profile variations.
- Collections above are curated indexes, not extra device slots or a claim that the firmware loads collection files.
- Static audit validates names, counts, parameter vectors and engine registration; listening on a physical FM-1 is still required for timbral approval.
- Do not advertise time-stretch, resampling, or multitrack audio recording unless separately implemented and verified.
