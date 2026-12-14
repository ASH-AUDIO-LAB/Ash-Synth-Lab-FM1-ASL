# ASH SYNTH LAB — BETA GOLD sampler capability audit

**Status:** source audit of the integrated branch; not a claim of physical FM-1 validation.

## Existing SAMPLE engine (`firmware/src/eng_sample.c`)

- IMA ADPCM sample playback with native-rate zones and key zones across the keyboard.
- Per-zone loop start/end and stored decoder state at the loop start.
- Tune / pitch transposition.
- Bit-depth reduction (`BITS`), loop on/off, low-pass cutoff and drive.
- Three user sample slots, each 80 KiB, at `0xA0000..0xDBFFF`.
- User samples are scanned and validated outside the audio ISR; invalid or missing sample data has a bounded sine fallback.
- The current SAMPLE engine does **not** expose dedicated sample START, END or REVERSE controls.

## Existing GRAIN engine (`firmware/src/eng_grain.c`)

- Granular playback over the same sample zones.
- Grain size 10–390 ms, density 1–98 grains/second, pitch, spread/position, random detune and reverse-grain share.
- Hann windowing and overlap-level compensation.
- Bounded per-part grain pool (12 grains), reverse windows (128 source samples), and a global decode-load cap.
- Short zones shorten the grain; missing sample data uses a bounded sine fallback.
- This is granular resynthesis, not time-stretch with preserved pitch.

## Existing SLICE engine and SLICES editor (`eng_slice.c`, `ui_slice.c`, `slice_store.c`)

- Built-in BREAK and PIANO sources plus the three user sample slots.
- DIV modes include equal divisions, AUTO transient slices and MAN hand-edited slices.
- Up to 32 manual slices.
- START trims the head / selects the starting slice; END trims the tail.
- SPLIT and JOIN edit the slice table.
- ONE, GATE and LOOP playback modes.
- REV plays a slice backwards using bounded decode windows.
- STUTTER and CHOP are existing original patterns/presets.
- Manual slice tables are saved with the user sample slot and restored when that material is present.

## Remaining sampler work for BETA GOLD

- Full-sample reverse and non-destructive start/end controls in SAMPLE itself, if they can be added without breaking existing sample zones and loops.
- More performance-oriented stutter/retrigger controls and safe live slice manipulation.
- Resampling / recording internal audio back into a user sample slot: **not evidenced in the current source audit**.
- Time-stretch independent of pitch: **not evidenced in the current source audit**. Do not equate GRAIN's variable-rate granular playback with true time-stretch.
- Confirm whether the FM-1 flash write path can record a new sample without corrupting existing slots, and measure ADC/input availability, buffer RAM, flash write latency and audio continuity before promising resampling.
- Add host tests for every new transform, storage interruption tests, and physical FM-1 listening/recording checks.

## Resource and safety rules

- Keep ADPCM decode and grain reverse windows bounded; no unbounded work in the audio ISR.
- Do not overwrite an existing user sample without explicit slot selection and confirmation.
- Do not write flash while a sample slot is actively being read unless the storage design proves it safe.
- A failed upload/recording must leave the previous valid sample and slice table recoverable.
- Keep user sample slots separate from projects, presets, OTA staging, autosave and scene storage.
