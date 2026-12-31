#!/bin/sh
# Tests RatOS.app as a player gets it: out of the disk image, in a folder of
# its own. macOS only.  usage: ci_mac_smoke.sh <folder with the .dmg> <version> [gl.dylib]
# The library is the one of ci_mac_gl.sh, for a Mac without a graphics card.
set -e
images=$(cd "$1" && pwd)
gl=${3:+$(cd "$(dirname "$3")" && pwd)/$(basename "$3")}
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'hdiutil detach -quiet "$work/disk" 2>/dev/null; rm -rf "$work"' EXIT
mkdir "$work/disk" "$work/game"
hdiutil attach -quiet -readonly -nobrowse -mountpoint "$work/disk" "$images"/RatOS-*-macos-universal.dmg
[ -L "$work/disk/Applications" ]
cp -R "$work/disk/." "$work/game"
codesign --verify --deep --strict "$work/game/RatOS.app"
python3 scripts/smoke_test.py --dir "$work/game" --gui --version "$2" ${gl:+--insert "$gl"}
