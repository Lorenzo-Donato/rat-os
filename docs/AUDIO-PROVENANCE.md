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
| `00 · Cold Boot (Sector 0)` (160 BPM, Dm9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `01 · Phosphor Midnight` (164 BPM, Cm9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `02 · R-07's Corridor` (168 BPM, F#m9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `03 · Stack Frame Drift` (166 BPM, Am11) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `04 · Pointers in the Rain` (170 BPM, Ebmaj9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `05 · Keith's Archive` (162 BPM, Gm9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `06 · Scrapyard Telemetry` (172 BPM, Bm9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `07 · Colony Transmission` (174 BPM, Em9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `08 · Sector 7 Siege` (176 BPM, Fm9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| `09 · Dawn Over the Heap` (162 BPM, Abmaj9) | Original procedural DSP composition | RatOS Project | `src/core/radio.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | N/A (native source) | Yes | Yes | None (project-owned) |
| Legacy DnB loops (`DNB_TITLE`..`DNB_BATTLE`) | Original procedural DSP composition | RatOS Project | `src/core/dnb.c` | Project-owned (original) | RatOS C17 DSP (`ratos_core`) | Preserved for compatibility | Yes | Yes | None (project-owned) |
| UI & Terminal Beeps (`BEEP_BOOT`..`BEEP_CARD`) | Original synthesized SFX | RatOS Project | `src/fx/beep.c` | Project-owned (original) | RatOS C17 DSP (`beep.c`) | Preserved unchanged | Yes | Yes | None (project-owned) |
| Offline OST Exports (`dist/ost/*.wav`, `*.ogg`) | Deterministic offline render of `radio.c` | RatOS Project | `tools/ost_export.c`, `scripts/export_ost.sh` | Project-owned (original) | `ost_export` + `ffmpeg` (libvorbis) | Encoded to Ogg Vorbis (`-q:a 6`) | Yes | Yes | None (project-owned) |

## Third-Party Audio Runtime Dependencies

- **Raylib 6.2** (zlib/libpng license, already listed in `packaging/THIRD-PARTY.txt`) — streams PCM audio via `miniaudio` (MIT-0 / public domain).
- **FFmpeg** (used offline only in `scripts/export_ost.sh` for optional Ogg Vorbis transcoding and EBU R128 loudness validation; not linked into `ratos` or required by players).

## References Consulted (Research Only)

Historical and aesthetic research consulted Atmospheric/Intelligent/Liquid Drum & Bass and 90s/Y2K console audio conventions (LTJ Bukem, Good Looking Records, *Logical Progression*, Seba, Peshay, Photek, Omni Trio, Calibre, Blu Mar Ten, Source Direct) purely for compositional principles (extended jazz harmony, breakbeat ghost-note dynamics, spatial reverb/delay contrast, smooth DJ transitions). Zero audio samples, melodies, or recordings were copied.
