# ASH SYNTH LAB — sound library catalog

**Target:** FM-1 BETA GOLD, four simultaneous parts and shared eight-voice budget.  
**Purpose:** inventory and sound-design guide for the actual firmware banks. This file does not create fictional audio assets or imply artist endorsement.

## Sound inventory

- **240 original ASH synth presets:** ten engine banks, 24 presets each. Names below are read from the firmware preset tables.
- **19 ASH SAMPLE profiles:** generated from the repository's credited PIANO, FLUTE and SAX source sets. Profiles are parameter variations; they are not 19 separately recorded sample packs.
- **Drum engine:** eight modeled lanes (kick, snare, clap, closed hat, open hat, tom, rim, bell). Kits are procedural/modelled, not WAV kits.
- **User preset capacity:** 32 slots in firmware. This is separate from factory banks.

## 1. Factory synth banks

### ANALOG — 24 presets
01. SAW LEAD
02. SOFT PAD
03. SQR BASS
04. PWM STR
05. ACID
06. SINE KEY
07. RAVE
08. SUB BASS
09. PLUCK
10. BRASS
11. WIND
12. STRINGS
13. ASH 303
14. TRIBE SUB
15. HYPNO PLS
16. DARK STAB
17. RITUAL SY
18. SHAMAN PAD
19. GRIT SUB
20. GLASS PLK
21. BASALT
22. OBSIDIAN
23. LOW TIDE
24. IRON VEIL

### TRIO — 24 presets
01. FAT BASS
02. ARP LEAD
03. SYNC LEAD
04. RING BELL
05. CHIP CHOIR
06. ASH SUB
07. TRIBE
08. DARK STB
09. IRON
10. RITUAL
11. PULSE TRIBE
12. KICK DUST
13. NIGHT PULSE
14. TRIBAL ENGINE
15. GRAVEL SUB
16. PHASE CLANG
17. WARPED TOM
18. HOLLOW DRIVE
19. BLADE SUB
20. VOLT STAB
21. PHASE KICK
22. STEPPED METAL
23. RUBBER TONE
24. TRIBAL SAW

### PHASE — 24 presets
01. BRASS
02. ORGAN
03. STRING
04. RESO
05. BELL
06. WIRE
07. ASH STB
08. METAL
09. HYPNO
10. RITUAL
11. DARK VECTOR
12. COLD ARC
13. SHARD
14. BLACK PRISM
15. GLASS NEEDLE
16. SUB ORACLE
17. FRACTURE
18. COLD MACHINE
19. NARROW PULSE
20. MIRROR TONE
21. RUSTED EDGE
22. SUB PHASER
23. ORBITAL GLASS
24. DENSE CIRCUIT

### LOFI — 24 presets
01. PULSE LD
02. WAVE BASS
03. ARP 8BIT
04. WAVE LEAD
05. STEP LEAD
06. ASH CHIP
07. DUST
08. BROKEN
09. TUNNEL
10. GRIT
11. RUST LOOP
12. DARK BYTE
13. TAPE GHOST
14. ASH MEMORY
15. BIT ROTOR
16. PIXEL GONG
17. TAPE MOTOR
18. GLITCH CHOIR
19. TINY ENGINE
20. CRACKLE PAD
21. SQUARE TICK
22. BROKEN TAPE
23. CHIP DRONE
24. NOISY STEP

### WHEEL — 24 presets
01. FULL ORGAN
02. JAZZ PERC
03. GOSPEL
04. SOFT FLUTE
05. ROCK DRIVE
06. ASH RITUAL
07. DARK ROTR
08. SUB CHOIR
09. IRON BARS
10. HYPNO KEYS
11. IRON PULSE
12. LOW ROTOR
13. IRON CHOIR
14. ROTARY SUB
15. BONE ORGAN
16. LOW REGISTER
17. METAL ROTARY
18. DUST CHORALE
19. CATHEDRAL
20. BASS ROTOR
21. FIFTH STACK
22. WORN REED
23. SUB HARMONIC
24. RITUAL ROTOR

### NOISE — 24 presets
01. WIND
02. RAIN
03. ARCADE
04. METAL
05. ASH DUST
06. DARK AIR
07. IRON RAIN
08. RITUAL
09. STATIC
10. TUNNEL
11. SUB STATIC
12. SUB HISS
13. CONCRETE
14. RITUAL STATIC
15. GRANITE
16. SUB PRESSURE
17. GLASS STATIC
18. WIND TUNNEL
19. AIR SHAFT
20. DUST IMPACT
21. DIGITAL FOG
22. METAL BREATH
23. SUB ENGINE
24. WHITE RITUAL

### VOICE — 24 presets
01. CHOIR AAH
02. VOX LEAD
03. WOW BASS
04. WHISPER
05. ASH HYPNO
06. DARK CHOIR
07. TRIBE FORM
08. METAL VOX
09. SHAMAN
10. DARK UTTER
11. THROAT
12. DROWNED
13. LOW CHANT
14. FORMANT KNIFE
15. BREATH TEMPLE
16. VOCAL SUB
17. BROKEN SPEECH
18. VOWEL DRONE
19. GUTTER TALK
20. HOLLOW CHANT
21. FORMANT PULSE
22. AIR MONK
23. LOW FORMANT
24. SHATTER VOX

### PHYS — 24 presets
01. BELL TREE
02. MARIMBA
03. PLUCK
04. BOWED METAL
05. KALIMBA
06. HAND DRUM
07. TOMS
08. DRONE STRING
09. HARP
10. ASH IRON
11. RITUAL BELL
12. DARK PLUCK
13. TRIBE SKIN
14. SHAMAN DRN
15. BASALT BELL
16. STEEL TICK
17. SKIN TOM
18. HOLLOW SKIN
19. MUTED ANVIL
20. GLASS CAVITY
21. RINGING PLATE
22. DAMPED WOOD
23. TUNED SLAB
24. DARK RESONATOR

### FM6 — 24 presets
01. TINE EP
02. BELL
03. FM BASS
04. BRASS
05. PAD
06. MARIMBA
07. ORGAN
08. PLUCK
09. GLASS FM
10. DARK FM
11. IRON BELL
12. HYPNO EP
13. TRIBE FM
14. METAL PLK
15. SHAMAN FM
16. SUB MOD
17. SUB ORBIT
18. GLASS SUB
19. RITUAL METAL
20. SUB CEREMONY
21. FM PRESSURE
22. HOLLOW FM
23. METAL SEQUENCE
24. DARK OPERATOR

### GRAIN — 24 presets
01. CLOUD PAD
02. GLITCH
03. FROZEN
04. SHIMMER
05. ASH MIST
06. DARK DUST
07. TRIBE AIR
08. IRON CLOUD
09. RITUAL DUST
10. CINDER
11. VOID RAIN
12. EMBER FIELD
13. ASHEN ORBIT
14. MICRO RITUAL
15. LOW SHARDS
16. PHANTOM BED
17. SILT MOTION
18. GLASS SWARM
19. BASS PARTICLE
20. SHARD FIELD
21. FROZEN RUST
22. SUB ATMOS
23. RITUAL DUST2
24. METAL GRAINS

## 2. ASH SAMPLE profiles

Source sets: PIANO, FLUTE and SAX from `assets/samples-cc0`, processed by `tools/gen_samples.py`.

01. ASH PIANO
02. DARK PIANO
03. PIANO DUST
04. FLUTE AIR
05. DARK FLUTE
06. SAX STAB
07. SAX GRAIN
08. TRIBE HIT
09. SUB PIANO
10. FLUTE RITUAL
11. SUB SAX
12. RITUAL SAX
13. SUB CHANT
14. SUB PIANO EDGE
15. PIANO GLASS
16. FLUTE DUST
17. FLUTE CUT
18. SAX IRON
19. SAX SHADOW

These profiles vary tuning, bit reduction, loop, filter and drive settings. They do not add new source recordings.

## 3. Modeled drum kits

The current selectable model kit names in the firmware include:

- STD
- 80
- 10
- 66
- 55
- 77
- DEEP
- TIGHT
- PERC

Legacy stored kit IDs 1–3 are compatibility aliases and resolve to the supported modeled kits; they are not additional unique kits. The DRUM engine exposes eight lanes and GM-note mapping. The Roland TR-8 remains a useful external drum source.

## 4. Performance-oriented sound collections

A more extensive twelve-collection performance index, including all 19 SAMPLE profiles and the modeled drum palette, is maintained in [ASH_PERFORMANCE_LIBRARY_RECIPES.md](ASH_PERFORMANCE_LIBRARY_RECIPES.md). Its references are checked by `tests/ash_performance_library_audit.py` during the host regression suite.


The following are curated browsing concepts over the factory presets above, not extra preset banks. A patch may appear in more than one collection.

| Collection | Intended role | Starting patches |
|---|---|---|
| Hypnotic low-end | stable sub, rolling bass, restrained movement | ANALOG: SUB BASS, TRIBE SUB, GRIT SUB; TRIO: FAT BASS, ASH SUB, GRAVEL SUB; FM6: FM BASS, SUB MOD |
| Hardgroove drive | short, percussive, syncopated stabs | ANALOG: DARK STAB, IRON VEIL; TRIO: PULSE TRIBE, VOLT STAB; PHASE: NARROW PULSE |
| Tribal percussion | tuned hits, toms, metallic accents | PHYS: HAND DRUM, TOMS, TRIBE SKIN, SKIN TOM; TRIO: WARPED TOM, PHASE KICK |
| Industrial metal | clang, grit, resonance and impact | PHASE: FRACTURE, RUSTED EDGE, DENSE CIRCUIT; PHYS: MUTED ANVIL, TUNED SLAB |
| Dark atmosphere | slow beds and restrained noise | GRAIN: DARK DUST, VOID RAIN, PHANTOM BED; NOISE: DARK AIR, SUB STATIC |
| Ritual / vocal | formants, choir and breath textures | VOICE: LOW CHANT, BREATH TEMPLE, HOLLOW CHANT; WHEEL: ASH RITUAL |
| Glass / cold | brittle, narrow, crystalline tones | FM6: GLASS FM, GLASS SUB; PHASE: BLACK PRISM, GLASS NEEDLE |
| Tape / degraded | unstable digital and worn textures | LOFI: TAPE GHOST, BIT ROTOR, BROKEN TAPE; NOISE: STATIC |
| Hypnotic sequence | repeating tonal motion and pulses | TRIO: NIGHT PULSE, STEPPED METAL; FM6: METAL SEQUENCE |
| Deep drones | sustained low-frequency layers | GRAIN: SUB ATMOS, BASS PARTICLE; VOICE: VOCAL SUB |
| Percussive keys | plucks and tuned rhythmic notes | PHYS: KALIMBA, STEEL TICK; ANALOG: GLASS PLK |
| Transition / impact | risers, noise and punctuation | NOISE: DUST IMPACT, DIGITAL FOG; GRAIN: EMBER FIELD |

## 5. Sound-design direction

Original ASH sound design may draw broad creative inspiration from the dark, hypnotic, tribal and hardgroove techno context associated with René Wise, Chlär, Setaoc Mas, Yanamaste, Future.666, Mython, Marcal, Zisko, Ignez, Lara and JKS. No presets, samples, branding or artist identities are copied or presented as collaborations/endorsements.

Design targets:
- restrained low-end with clear kick/bass separation;
- evolving but controlled filter and modulation movement;
- short metallic/transient material for groove;
- dark, sparse atmospheres that leave room for percussion;
- performance-safe levels and predictable preset gain.

## 6. Evidence and release notes

- The static sound audit checks bank sizes, duplicate names/parameter vectors, parameter bounds, engine registration and the 19-profile generator table.
- Passing a static audit does **not** prove sound quality. Every bank still needs listening review on the target hardware.
- Sample source attribution is retained in `assets/samples-cc0/ATTRIBUTION.txt` and `CREDITS.txt`.
- Do not advertise time-stretch, resampling, or additional sample kits unless those functions are implemented and measured on the FM-1.
