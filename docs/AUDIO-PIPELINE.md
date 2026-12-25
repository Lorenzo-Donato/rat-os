# RatOS — Audio Architecture, Pipeline & Auditory Playtest Protocol

## 1. Architecture Overview (RAT-FM Radio Engine)

RatOS's audio engine separates **headless DSP synthesis & musical direction** (`src/core/radio.h`, `src/core/radio.c`) from **platform audio streaming** (`src/fx/music.h`, `src/fx/music.c`):

- **Sample Rate & Format:** 44,100 Hz, 16-bit signed PCM, Stereo (`RADIO_CHANNELS = 2`), streamed on a dedicated lock-free `miniaudio` audio callback (`SetAudioStreamCallback` in `src/fx/music.c`) so Alt-Tab, window dragging, or display stalls never cause buffer underruns or cutouts.
- **Memory & CPU Footprint:** ~320 KB static/once-allocated engine struct (zero runtime heap allocations inside the streaming loop), running at ~50x realtime (~2% of one CPU core).
- **Dual-Deck DJ Transition Engine:**
  - Two independent synthesis decks (`decks[2]`) allow tracks to overlap seamlessly.
  - Natural radio cycling enters an **8-bar equal-power DJ crossfade** (`cos` / `sin`) aligned to 4-bar phrases.
  - **Sub-Bass Handoff:** A 135 Hz high-pass swap removes low-end from the incoming deck in the first half of the fade and from the outgoing deck in the second half, eliminating sub-bass mud and phase cancellation.
  - Shared master stereo ping-pong tape delay and Schroeder algorithmic reverb preserve natural tails across transitions.
- **Six-Phase Emotional Wave Architecture:** Every track evolves through `Immersion -> Ascent -> Trance -> Rest (Breakdown) -> Return -> Dissolution` with 4-, 8-, 16-, and 32-bar micro-variations (ghost-note velocity/pitch jitter, break fills, ride/shaker entries, Rhodes inversions, sparse RatOS leitmotif chimes).
- **Anti-Fatigue Mastering Chain:**
  - Unconditionally stable **Cytomic TPT State-Variable Filters** across pads, breaks, and percussion.
  - Mono-centered sub-bass with click-free portamento glide.
  - Soft upper-frequency smoothing (~12.8 kHz) to keep hi-hats and rides comfortable over multi-hour coding sessions.
  - 24 Hz DC-blocking filter, warm `tanh` analog tape glue, and stereo-linked peak limiter targeting **-18 to -14 LUFS** integrated and **< -1.0 dBTP** true peak.

## 2. Adaptive Gameplay & User Controls

- **Listening Modes (`settings.ini`: `music_mode`, `music_intensity`):**
  - `Adaptive`: Context-weighted shuffle bag with 1.6 s context hysteresis and 18 s switch cooldown. Compiling/errors in RatStudio never interrupt playback.
  - `Focus`: Stabilizes energy and softens percussion brightness for deep programming sessions.
  - `Ambient`: Recedes drums, elevating pads, Suitcase Rhodes, sub warmth, and subtle rain/CRT air.
  - `Continuous Jungle`: Keeps rolling breakbeats and sub-bass active across all screens while cycling all 10 tracks.
- **In-Game Controls:**
  - `Alt+N`: Next track (2.4 s smooth DJ crossfade + RAT-FM toast).
  - `Alt+P`: Previous track.
  - `Alt+M`: Cycle listening mode.
  - Desk Terminal: `radio`, `radio next`, `radio prev`, `radio list`, `radio play <0-9>`, `radio mode adaptive|focus|ambient|jungle`.
  - Options menu: `Modo da rádio (RAT-FM)`, `Intensidade musical`, plus master/music/SFX volumes and mute toggles.
  - **Now Playing Toast:** Non-intrusive amber CRT pill displayed top-right whenever a track begins or transitions (`♪ <Title> · <BPM> BPM · <Key>`), automatically hidden during `--script` runs.

## 3. Reproducible Offline OST Export Pipeline

To export standalone continuous mixes and run objective EBU R128 loudness measurements:

```bash
./scripts/export_ost.sh
```

Or invoke `build/ost_export` directly for custom tracks, durations, modes, or deterministic seeds:

```bash
cmake --build build --target ost_export
./build/ost_export --list
./build/ost_export --track 1 --seconds 210 --seed 0x52415437 --out dist/ost/01_Phosphor_Midnight.wav
./build/ost_export --session focus --seconds 1800 --out dist/ost/RatOS_Deep_Focus_30min.wav
```

Generated exports live in `dist/ost/` (outside git history) so the repository stays lean while every mix remains bit-for-bit reproducible from source and seed.

## 4. Expanding the Catalogue

To add a new track:
1. Increment `RADIO_TRACK_COUNT` in `src/core/radio.h`.
2. Append a `TrackSpec` entry to `radio_tracks[]` in `src/core/radio_tracks.c` defining title, bilingual subtitle, key, BPM, bar length, preferred context bitmask, break/bass/texture style, chord voicings, an 8-step motif and a two-bar opening phrase. The 32 slots of `phrase` represent sixteenth notes. Each nonzero value starts a lead note. The phrase returns after the break. The rhythm test compares attacks in musical time, independent of BPM. Single-track exports start at the first sample so the opening survives export.
3. Update `docs/AUDIO-PROVENANCE.md` and run `ctest --test-dir build` + `./scripts/export_ost.sh`.

## 5. Auditory Playtest Protocol (Human Listening Verification)

Automated EBU R128 and DSP measurements cannot judge how the music feels, so a person has to listen to it as well. Recommended listening checklist:

1. **Headphones (Closed-Back / IEM) — 15+ min in RatStudio (`Focus` & `Adaptive` modes):**
   - Confirm hi-hats and rides cause zero harshness or ear fatigue.
   - Verify compiling (`F5`), triggering errors, and stepping memory (`F7`) never cause clicks, gaps, or music restarts.
2. **Speakers / Laptop Built-In Speakers — 10 min in Desk & Story Mode:**
   - Verify Rhodes voicings, pads, and bass remain balanced and intelligible at low volume (mono compatibility).
3. **DJ Transitions (`Alt+N` / `Alt+P` and natural track end):**
   - Confirm crossfades have no sub-bass mud, no phase hollowing, no pops, and the top-right `♪` toast matches the audible track change.
4. **Arena & Battle Transitions (`Adaptive` mode):**
   - Verify smooth escalation from Arena Prep -> Battle -> Critical -> Victory/Defeat without abrupt cuts.
5. **Standalone OST Export (`dist/ost/RatOS_OST_Continuous_Mix.ogg`):**
   - Listen outside RatOS while working/coding to evaluate groove, emotional pacing, and long-term listenability.
