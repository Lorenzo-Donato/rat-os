# RatOS — Audio Provenance & Licensing Manifest (Operation Audio Renaissance)

This manifest documents the origin, synthesis method, tools, and commercial redistribution rights for every musical and sound asset in **RatOS** and **Rats: Arena**.

## Licensing Summary

**100% of RatOS's audio assets are generated algorithmically in-house from original C17 DSP code (`src/core/radio.c`, `src/core/dnb.c`, `src/fx/beep.c`).**

- **External copyrighted samples used:** None (0).
- **YouTube/broadcast rips or third-party stems used:** None (0).
- **External AI model weights or paid APIs required:** None (0).
- **Commercial distribution status:** Fully cleared for commercial and open-source distribution under the RatOS repository license with zero attribution encumbrances or third-party royalties.

## Asset Provenance Table

| Asset / Track | Origin | Author | Source / URL | License | Tooling Used | Modifications | Commercial Use | Redistribution | Attribution Required |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `00 · Cold Boot (Sector 0)` (152 BPM, Dm9, Ambient Dub) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `01 · Phosphor Midnight` (164 BPM, Cm9, Liquid DnB) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `02 · Subterranean Umbra` (74 BPM, C#phryg, Dark Umbral Drone) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `03 · Black Circuit Abyss` (92 BPM, Ebm, Gloomy Halftime) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `04 · Glass Rain Over Sector 4` (162 BPM, F#maj9, Ultra-Ambient Liquid) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `05 · Stack Frame Drift` (158 BPM, Am11, Tape Ambient DnB) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `06 · Null Pointer Anomaly` (172 BPM, G7/8, Experimental 7/8 Glitch) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `07 · Neon Bebop Overdrive` (264 BPM, Bb13, Hyper-Jazzstep) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `08 · Midnight Cafe at 288` (288 BPM, Fmaj9, 12/8 Hyper-Jazz Jungle) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `09 · Keith's Archive` (142 BPM, Gm9, Deep Ambient Dub) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `10 · Scrapyard Telemetry` (178 BPM, Bm9, Experimental Acid-Break) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `11 · Colony Transmission` (172 BPM, Em9, Atmospheric Jungle) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `12 · Sector 7 Siege` (170 BPM, Fm9, Dark Techstep) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `13 · Dawn Over the Heap` (160 BPM, Abmaj9, Uplifting Liquid) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| Legacy DnB loops (`DNB_TITLE`..`DNB_BATTLE`) | Original procedural DSP composition | RatOS Project | `src/core/dnb.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | Preserved for compatibility | Yes | Yes | None (project-owned) |
| UI & Terminal Beeps (`BEEP_BOOT`..`BEEP_CARD`) | Original synthesized SFX | RatOS Project | `src/fx/beep.c` | Project-owned (original) | RatOS C17 DSP (`beep.c`) | Preserved unchanged | Yes | Yes | None (project-owned) |
| Offline OST Exports (`dist/ost/*.wav`, `*.ogg`) | Deterministic offline render of `radio.c` | RatOS Project | `tools/ost_export.c`, `scripts/export_ost.sh` | Project-owned (original) | `ost_export` + `ffmpeg` (libvorbis) | Encoded to Ogg Vorbis (`-q:a 6`) | Yes | Yes | None (project-owned) |

## Third-Party Audio Runtime Dependencies

- **Raylib 6.2** (zlib/libpng license, already listed in `packaging/THIRD-PARTY.txt`) — streams PCM audio via `miniaudio` (MIT-0 / public domain).
- **FFmpeg** (used offline only in `scripts/export_ost.sh` for optional Ogg Vorbis transcoding and EBU R128 loudness validation; not linked into `ratos` or required by players).

## References Consulted (Research Only)

Historical and aesthetic research consulted Atmospheric/Intelligent/Liquid Drum & Bass and 90s/Y2K console audio conventions (LTJ Bukem, Good Looking Records, *Logical Progression*, Seba, Peshay, Photek, Omni Trio, Calibre, Blu Mar Ten, Source Direct) purely for compositional principles (extended jazz harmony, breakbeat ghost-note dynamics, spatial reverb/delay contrast, smooth DJ transitions). Zero audio samples, melodies, or recordings were copied.
