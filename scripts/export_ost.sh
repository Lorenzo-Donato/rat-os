#!/usr/bin/env bash
set -euo pipefail

# Reproducible RatOS Original Soundtrack export & EBU R128 validation pipeline.
# Builds ost_export from ratos_core, renders standalone sessions into dist/ost/,
# transcodes distribution Ogg Vorbis files, and measures real LUFS / True Peak.

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${ROOT}/build"
OUT="${ROOT}/dist/ost"
mkdir -p "${OUT}"

cmake --build "${BUILD}" --target ost_export -j"$(nproc)"
EXPORTER="${BUILD}/ost_export"

echo "=== RAT-FM Tracklist ==="
"${EXPORTER}" --list

echo ""
echo "=== Rendering Continuous Sessions ==="
"${EXPORTER}" --session ost     --seconds 300 --out "${OUT}/RatOS_OST_Continuous_Mix.wav"
"${EXPORTER}" --session focus   --seconds 240 --out "${OUT}/RatOS_Deep_Focus_Session.wav"
"${EXPORTER}" --session jungle  --seconds 240 --out "${OUT}/Rats_Arena_Jungle_Session.wav"
"${EXPORTER}" --session ambient --seconds 180 --out "${OUT}/RatOS_Ambient_Archives.wav"

if command -v ffmpeg >/dev/null 2>&1; then
    echo ""
    echo "=== Encoding Ogg Vorbis & Measuring Real LUFS / True Peak ==="
    for wav in "${OUT}"/*.wav; do
        ogg="${wav%.wav}.ogg"
        ffmpeg -y -hide_banner -loglevel error -i "${wav}" -c:a libvorbis -q:a 6 "${ogg}"
        echo "--- $(basename "${wav}") ---"
        ffmpeg -hide_banner -i "${wav}" -af "ebur128=peak=true" -f null - 2>&1 | grep -E "I:|LRA:|Peak:" | tail -n 6
    done
fi
