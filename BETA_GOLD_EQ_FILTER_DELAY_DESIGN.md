# ASL BETA GOLD — EQ and Filter Delay implementation notes
Date: 2026-12-14
Status: design specification only; no DSP implementation is claimed by this document.

## EQ: required behaviour
- Four visible, independently editable EQ points/bands on the device graph.
- Every one of the four audio parts stores its own four-band EQ settings. Editing Track 1 must never alter Tracks 2–4.
- A separate four-band master EQ has independent settings and does not overwrite track EQ.
- Each point must expose frequency, gain and Q/bandwidth, with a usable neutral/default state and safe parameter bounds.
- Parameter changes must be smoothed; loading a preset/project or switching tracks must not produce a click or copy another track's state.
- The display graph and encoder values must represent the same coefficients/parameters; no hidden parameter quantization that makes the point jump unexpectedly.

## Proposed DSP placement
- Per-track EQ: after the existing DIST and INSERT processing, before SLICER, track level, pan and send taps. This means the part's own sound and its sends are shaped consistently. Verify the placement against the desired SLICER transient behaviour before merging.
- Master EQ: after the stereo mix and master performance FX, before the final limiter/soft clipper. This gives the master EQ control over the complete mix while leaving the limiter as the final safety stage.
- Keep the existing ANALOG LP/BP/HP filter, performance LPF/HPF and INSERT effects untouched; they are different tools.

## DSP and memory constraints
- Use a bounded fixed-point biquad or similarly low-cost stable filter implementation; no floating point in the audio ISR.
- Four bands per part means 16 filter sections across the four tracks, plus four stereo master sections. Measure the actual cost rather than assuming it fits.
- A mono per-track signal path can share filter state across left/right because the track is summed before panning; the master path is stereo and requires separate L/R states.
- Store only the minimum required state per section. Do not allocate a full delay line for EQ.
- Precompute or incrementally smooth coefficients outside the hottest per-sample path where possible. Ensure coefficient updates are atomic/block-safe and second-core ownership is respected.
- Do not consume the track_t alignment padding without proving the exact struct size and alignment after compilation. If state is needed, allocate it deliberately in the shared pool and account for all four tracks plus master.
- Validate worst-case CPU with all four parts active, four EQ bands enabled, high polyphony, inserts, reverb, delay and the performance layer. Compare target instruction counts and host timing against the checked-in budgets.

## Persistence and compatibility
- Append new parameter IDs; never insert/reorder existing IDs.
- Extend project and user-preset serialization with an explicit version/length strategy. Old projects and presets must load with all EQ bands neutral.
- Track EQ belongs to each track's stored parameters. Master EQ belongs to global settings/project state and must be included in backup/restore.
- Verify editor protocol and browser editor compatibility; do not make device-only controls silently disappear from the editor.

## EQ test matrix
1. Neutral EQ is bit-identical (or within a documented rounding tolerance) to the pre-EQ signal.
2. Each band independently boosts/cuts its intended region; frequency and Q sweeps are stable and monotonic.
3. No DC offset, NaN-like overflow, clipping regression or runaway resonance at all parameter corners.
4. Track-state isolation: changing one track has no effect on any other track.
5. Master EQ is independent of every track EQ and follows the master signal only.
6. No clicks on parameter moves, track changes, preset/project load, stop/start or second-core handoff.
7. Project/user-preset round trip, backup/restore and loading of every supported older format.
8. Full CPU, pool/RAM and target instruction budget under worst-case load.
9. UI render, graph point positioning, encoder response, labels, localization and string audit.

## Filter Delay: separate effect requirement
The requested Filter Delay must be a distinct effect identity and parameter set, not a renamed version of the existing tempo delay, INSERT flanger/phaser, or performance LPF/HPF.
- Define the number of taps/voices, sync divisions, filter mode per tap, feedback path, stereo routing and wet/dry control before coding.
- Bound feedback mathematically and test all maximum-feedback / maximum-resonance combinations for stability.
- Keep delay memory static and shared where possible; no per-track duplicated long delay buffers unless the memory budget proves they fit.
- Decide and document whether the first BETA GOLD version exposes it as a master performance effect, a per-track send/insert, or both. Avoid implementing both paths until the CPU/RAM cost is measured.
- Add host tests for impulse response, tap timing, filter response, stereo separation, tempo/external-clock sync, feedback decay, exact silence after the tail, parameter smoothing, and CPU cost.


## Source-verified integration details

The source-level audio path is now confirmed:
- Per-track order is `track_render -> DIST -> INSERT -> SLICER -> performance mute -> level/pan/sends`. The INSERT is explicitly documented in source as 580 bytes per track in the shared pool.
- Each track's signal is mono before pan. The four-band track EQ can therefore use one state chain per band per track; it must run before the existing level/pan/send calculation. Keep the existing INSERT and SLICER order intact unless listening/tests prove a different placement is required.
- The common stereo master path converges at `master_out()`. Both ordinary mixing and the performance-FX path call it. The master EQ must be applied to L/R immediately before the current master DC block / speaker processing / limiter / soft clipper, so it affects the whole output and does not get bypassed when performance FX are active.
- Do not insert master EQ only in the ordinary `mix_block()` branch: that would make the performance path behave differently.
- The eight `NLANE` entries already in `core.h` are DRUM kit lanes, not eight melodic sequencer lanes. The virtual eight-lane arrangement layer remains a new sequencer feature over four actual audio parts.

### Preliminary memory arithmetic (not a substitute for linker measurements)
A compact four-band biquad implementation has a small state footprint compared with any delay-line effect. With four 32-bit delay states per mono section, the track state is 4 bands × 4 states × 4 bytes = 64 bytes per track (256 bytes for four tracks). A stereo master needs 4 bands × 4 states × 4 bytes × 2 channels = 128 bytes. This is 384 bytes of filter state before coefficients, smoothing ramps and alignment. Coefficients and transition state must be measured in the actual pool/map file; no estimate is accepted as a build budget.

### Mandatory master-path tests
Run identical EQ tests with performance FX disabled and enabled. Confirm the master curve is the same in both routes, the limiter remains last, and the EQ cannot be bypassed by entering/exiting the performance layer.
