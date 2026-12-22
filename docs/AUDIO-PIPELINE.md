# RatOS — Audio Architecture, Pipeline & Auditory Playtest Protocol

## 1. Architecture Overview (RAT-FM Radio Engine)

RatOS's audio engine separates **headless DSP synthesis & musical direction** (`src/core/radio.h`, `src/core/radio.c`) from **platform audio streaming** (`src/fx/music.h`, `src/fx/music.c`):

- **Sample Rate & Format:** 44,100 Hz, 16-bit signed PCM, Stereo (`RADIO_CHANNELS = 2`), rendered directly inside Raylib/miniaudio's real-time audio callback (`MUSIC_STREAM_FRAMES = 4096`) with lock-free UI handoff so Alt-Tab, window focus changes, or compositor stalls never cause dropouts or stuttering.
- **Memory & CPU Footprint:** ~420 KB once-allocated engine struct (zero runtime heap allocations inside the audio callback), running at ~30x–54x realtime (~2–3% of one CPU core).
- **14 Radically Distinct Multi-Engine Compositions (74–288 BPM):**
  - **5 Drum Kit Engines:** Vintage Jungle Break (`KIT_VINTAGE_BREAK`), Dark Umbral Percussion (`KIT_UMBRAL_DARK`), Acoustic Jazz Brush/Ride (`KIT_JAZZ_BRUSH`), Glitch/IDM Micro-Percussion (`KIT_GLITCH_IDM`), and Warm Analog Dub (`KIT_DUB_ANALOG`).
  - **5 Pad Engines:** Warm Rompler (`PAD_ROMPLER`), Dark Detuned Umbral Drone (`PAD_UMBRAL_DRONE`), Shimmering Glass Fifths (`PAD_GLASS_SHIMMER`), Hammond B3 Jazz Organ with Leslie rotary (`PAD_JAZZ_ORGAN`), and Granular Tape Cloud (`PAD_TAPE_GRANULAR`).
  - **5 Keys & 4 Lead Engines:** Suitcase Rhodes, Acoustic Jazz Piano, Sonar Abyssal Bells, Acid 303 Pluck, Ambient Shimmer Guitar; plus Chime, Muted Jazz Horn, Umbral Whisper, and Glitch FM leads.
  - **Variable Meters:** True `4/4` (16 steps/bar), odd-meter `7/8` (14 steps/bar on Track 6 *Null Pointer Anomaly*), and swung `12/8` (12 steps/bar on Track 8 *Midnight Cafe at 288*).
  - **Genre Spectrum:** Dark low-BPM umbral drone (74 BPM, C# Phrygian) and gloomy ritual halftime (92 BPM, Ebm), ultra-ambient liquid & dub jungle (142–164 BPM), experimental 7/8 glitch & acid breaks (172–178 BPM), dark techstep jungle (170 BPM), and hyper-speed bebop/jazz-jungle (264 & 288 BPM).
- **Dual-Deck DJ Transition Engine:**
  - Two independent synthesis decks (`decks[2]`) allow tracks to overlap seamlessly, even across extreme tempo jumps (validated 74 BPM -> 288 BPM with zero clicks/pops).
  - Natural radio cycling enters an **8-bar equal-power DJ crossfade** (`cos` / `sin`) aligned to 4-bar phrases.
  - **Sub-Bass Handoff:** A 135 Hz high-pass swap removes low-end from the incoming deck in the first half of the fade and from the outgoing deck in the second half, eliminating sub-bass mud and phase cancellation.
  - Shared master stereo ping-pong tape delay (up to 1.48 s buffer supporting down to 68 BPM) and Schroeder algorithmic reverb preserve natural tails across transitions.
- **Six-Phase Emotional Wave Architecture:** Every track evolves through `Immersion -> Ascent -> Trance -> Rest (Breakdown) -> Return -> Dissolution` with 4-, 8-, 16-, and 32-bar micro-variations, 16-step melodic phrases, chord B-sections, break fills, and sparse RatOS leitmotifs.
- **Anti-Fatigue Mastering Chain:**
  - Unconditionally stable **Cytomic TPT State-Variable Filters** across pads, breaks, and percussion.
  - Mono-centered sub-bass with click-free portamento glide.
  - Soft upper-frequency smoothing (~12.8 kHz) to keep hi-hats and rides comfortable over multi-hour coding sessions.
  - 24 Hz DC-blocking filter, warm `tanh` analog tape glue, and stereo-linked peak limiter. Measured across all 14 tracks (60 s renders): **0 clips**, peak **-5.51 to -4.13 dBFS**, RMS **-17.83 to -14.01 dBFS** (spectral ZCR spanning 142.5 Hz dark drone to 996.4 Hz bright liquid). EBU R128 (`ffmpeg ebur128=peak=true`): continuous 180 s OST mix **-16.3 LUFS / LRA 4.6 LU / -4.5 dBTP**; Track 2 (74 BPM umbral drone) **-14.5 LUFS / -4.3 dBTP**; Track 6 (172 BPM 7/8 glitch) **-15.9 LUFS / -4.1 dBTP**; Track 8 (288 BPM hyper-jazz) **-14.3 LUFS / -4.3 dBTP**.

## 2. Adaptive Gameplay & User Controls

- **Listening Modes (`settings.ini`: `music_mode`, `music_intensity`):**
  - `Adaptive`: Context-weighted shuffle bag with 1.6 s context hysteresis and 18 s switch cooldown. Compiling/errors in RatStudio never interrupt playback.
  - `Focus`: Stabilizes energy and softens percussion brightness for deep programming sessions.
  - `Ambient`: Recedes drums, elevating pads, Rhodes, ambient guitar, umbral warmth, and subtle rain/CRT air.
  - `Continuous Jungle`: Keeps rolling breakbeats and sub-bass active across all screens while cycling all 14 tracks.
- **In-Game Controls:**
  - `Alt+N`: Next track (2.4 s smooth DJ crossfade + RAT-FM toast).
  - `Alt+P`: Previous track.
  - `Alt+M`: Cycle listening mode.
  - Desk Terminal: `radio`, `radio next`, `radio prev`, `radio list`, `radio play <0-13>`, `radio mode adaptive|focus|ambient|jungle`.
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
2. Append a `TrackSpec` entry to `tracks[]` in `src/core/radio.c` defining title, bilingual subtitle, key, BPM, bar length, preferred context bitmask, break/bass/texture style, chord voicings, and 8-step leitmotif.
3. Update `docs/AUDIO-PROVENANCE.md` and run `ctest --test-dir build` + `./scripts/export_ost.sh`.

## 5. Auditory Playtest Protocol (Human Listening Verification)

Because the development agent cannot physically hear audio output, human auditory verification is required alongside the automated EBU R128 / DSP measurements. Recommended listening checklist:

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
