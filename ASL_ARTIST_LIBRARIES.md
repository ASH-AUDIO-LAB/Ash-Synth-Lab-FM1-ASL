# ASH SYNTH LAB — Artist-reference sound libraries

These are **original ASH sound-design collections** grouped by the user's stated sonic references. They are not artist presets, recreations, samples, endorsements or collaborations. The labels describe the direction of the sound-design brief only.

The collections use the twelve ASH-designed presets already present at the end of each fixed synth bank, plus twelve of the generated SAMPLE profiles. They are selectable through the preset browser's category filter. Factory sounds and the original factory presets remain in place.

## Collections

| Browser category | Sound-design direction |
|---|---|
| RENE WISE | restrained hypnotic movement, deep/sub weight, patient modulation, sparse metallic detail |
| SETAOC MAS | precise, dry and driving low-end, focused transients, controlled repetition |
| CHLAR | sharp, tactile percussion, clipped metallic tones, energetic rhythmic movement |
| YANAMASTE | tribal/ritual pulse, syncopated movement, dark resonant textures |
| MULERO | industrial tension, dense midrange, evolving mechanical sequences |
| FUTURE.666 | aggressive distortion, dark pressure, hard-edged synthetic percussion |
| MYTHON | minimal low-end architecture, restrained modulation, hypnotic repetition |
| MARCAL | rolling groove, resonant stabs, shifting rhythmic accents |
| ZISKO | raw analogue grit, unstable pitch, rough metallic edges |
| IGNEZ | deep atmosphere, spacious resonance, slow evolving textures |
| LARA | fluid harmonic movement, glassy tones, atmospheric detail |
| JKS | hardgroove drive, tribal energy, forceful rhythmic and metallic layers |

## FM6 factory voice expansion

The FM6 six-operator engine now defines sixteen original factory voices (up from eight). The eight additions are:

- **SUB PULSE** — focused sub layer with a restrained FM edge.
- **RITUAL FM** — dark, syncopated metallic tone with slow movement.
- **IRON STAB** — short, hard-edged industrial chord stab.
- **DARK GLASS** — tuned, glassy metallic layer for hypnotic accents.
- **GROOVE TICK** — short percussive FM tick for offbeat detail.
- **LOW MACHINE** — weighty low-register sequence voice.
- **HAUNTED AIR** — evolving atmospheric pad.
- **TAPE PERC** — dry, transient-focused synthetic percussion.

These are newly authored parameter definitions in the repository's FM6 voice format, not recordings or artist presets. Their generated 128-byte patch records are included in the firmware build; actual audibility, gain staging and CPU headroom still need target and hardware verification.

## Preset index

Each row lists the corresponding preset in the same category across the engine banks. The SAMPLE entry is a generated profile using the existing CC0 PIANO / FLUTE / SAX source material; it is not a new recording.

| Collection | ANALOG | TRIO | PHASE | LOFI | WHEEL | NOISE | VOICE | PHYS | FM6 | GRAIN | SAMPLE |
|---|---|---|---|---|---|---|---|---|---|---|---|
| RENE WISE | ASH 303 | NIGHT PULSE | SHARD | TAPE GHOST | IRON CHOIR | CONCRETE | LOW CHANT | TRIBE SKIN | TRIBE FM | ASHEN ORBIT | TRIBE HIT |
| SETAOC MAS | TRIBE SUB | TRIBAL ENGINE | BLACK PRISM | ASH MEMORY | ROTARY SUB | RITUAL STATIC | FORMANT KNIFE | SHAMAN DRN | METAL PLK | MICRO RITUAL | SUB PIANO |
| CHLAR | HYPNO PLS | GRAVEL SUB | GLASS NEEDLE | BIT ROTOR | BONE ORGAN | GRANITE | BREATH TEMPLE | BASALT BELL | SHAMAN FM | LOW SHARDS | FLUTE RITUAL |
| YANAMASTE | DARK STAB | PHASE CLANG | SUB ORACLE | PIXEL GONG | LOW REGISTER | SUB PRESSURE | VOCAL SUB | STEEL TICK | SUB MOD | PHANTOM BED | SUB SAX |
| MULERO | RITUAL SY | WARPED TOM | FRACTURE | TAPE MOTOR | METAL ROTARY | GLASS STATIC | BROKEN SPEECH | SKIN TOM | SUB ORBIT | SILT MOTION | RITUAL SAX |
| FUTURE.666 | SHAMAN PAD | HOLLOW DRIVE | COLD MACHINE | GLITCH CHOIR | DUST CHORALE | WIND TUNNEL | VOWEL DRONE | HOLLOW SKIN | GLASS SUB | GLASS SWARM | SUB CHANT |
| MYTHON | GRIT SUB | BLADE SUB | NARROW PULSE | TINY ENGINE | CATHEDRAL | AIR SHAFT | GUTTER TALK | MUTED ANVIL | RITUAL METAL | BASS PARTICLE | SUB PIANO EDGE |
| MARCAL | GLASS PLK | VOLT STAB | MIRROR TONE | CRACKLE PAD | BASS ROTOR | DUST IMPACT | HOLLOW CHANT | GLASS CAVITY | SUB CEREMONY | SHARD FIELD | PIANO GLASS |
| ZISKO | BASALT | PHASE KICK | RUSTED EDGE | SQUARE TICK | FIFTH STACK | DIGITAL FOG | FORMANT PULSE | RINGING PLATE | FM PRESSURE | FROZEN RUST | FLUTE DUST |
| IGNEZ | OBSIDIAN | STEPPED METAL | SUB PHASER | BROKEN TAPE | WORN REED | METAL BREATH | AIR MONK | DAMPED WOOD | HOLLOW FM | SUB ATMOS | FLUTE CUT |
| LARA | LOW TIDE | RUBBER TONE | ORBITAL GLASS | CHIP DRONE | SUB HARMONIC | SUB ENGINE | LOW FORMANT | TUNED SLAB | METAL SEQUENCE | RITUAL DUST2 | SAX IRON |
| JKS | IRON VEIL | TRIBAL SAW | DENSE CIRCUIT | NOISY STEP | RITUAL ROTOR | WHITE RITUAL | SHATTER VOX | DARK RESONATOR | DARK OPERATOR | METAL GRAINS | SAX SHADOW |

## Scope and verification

- The category IDs are append-only so existing saved user-preset category values remain compatible.
- The factory category table assigns the collections to the existing ASH preset slots; it does not add DSP engines or increase preset storage.
- The sample profiles are parameter variations of the repository's existing CC0 source sets. No third-party artist audio or copyrighted preset data is included.
- Static category/preset mapping is subject to the firmware regression build. Sound quality and level matching still require listening tests on the FM-1.
