#!/bin/sh
# Builds, tests and packages RatOS on Linux x64 or macOS.  Output: dist/out/
#   RatOS-<v>-linux-x64-portable.tar.gz, RatOS-<v>-linux-x86_64.AppImage
#   (AppImage needs curl, or APPIMAGETOOL=/path) and SHA256SUMS.txt;
#   on a Mac, RatOS-<v>-macos-universal.dmg instead.
# Needs: cmake, gcc/clang, git, python3, and the X11/GL development packages:
#   Debian/Ubuntu: libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
# usage: scripts/build-local.sh [--skip-tests] [--no-appimage]
set -e
cd "$(dirname "$0")/.."
tests=1; appimage=1
for a in "$@"; do
    case $a in
        --skip-tests) tests=0 ;;
        --no-appimage) appimage=0 ;;
        *) echo "unknown option $a" >&2; exit 2 ;;
    esac
done
version=$(sed -n 's/^project(RatOS VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
[ -n "$version" ] || { echo "version not found in CMakeLists.txt" >&2; exit 1; }
echo "RatOS $version"

mac=0; [ "$(uname)" = Darwin ] && mac=1
if [ $mac = 1 ]; then
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"
else
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
fi
cmake --build build -j
[ $tests = 1 ] && ctest --test-dir build --output-on-failure

rm -rf dist
if [ $mac = 1 ]; then
    python3 scripts/package.py stage --platform macos --build-dir build --out dist/stage --version "$version"
    sh packaging/macos/make-dmg.sh dist/stage "$version" dist/out
    sh scripts/ci_mac_smoke.sh dist/out "$version"
    python3 scripts/package.py checksums dist/out
    echo "Done: $PWD/dist/out"
    exit
fi
python3 scripts/package.py stage --platform linux --build-dir build --out dist/stage --version "$version"
python3 scripts/package.py archive --platform linux --stage dist/stage --version "$version" --out dist/out
if [ $appimage = 1 ]; then
    sh packaging/linux/make-appimage.sh dist/stage "$version" dist/out
fi

mkdir -p dist/smoke && tar -xzf dist/out/RatOS-"$version"-linux-x64-portable.tar.gz -C dist/smoke
if [ -n "$DISPLAY" ] || [ -n "$WAYLAND_DISPLAY" ]; then gui=--gui; elif command -v xvfb-run >/dev/null; then gui=xvfb; else gui=; fi
if [ "$gui" = xvfb ]; then
    xvfb-run -a -s "-screen 0 1920x1080x24" python3 scripts/smoke_test.py --dir dist/smoke/RatOS --gui --version "$version"
else
    python3 scripts/smoke_test.py --dir dist/smoke/RatOS $gui --version "$version"
fi
python3 scripts/package.py checksums dist/out
echo "Done: $PWD/dist/out"
