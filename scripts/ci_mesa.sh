#!/bin/sh
# Puts Mesa's software OpenGL in the given folders, beside a ratos.exe, so that
# a Windows runner without a graphics card can open the game window. Only for
# tests: it is never packaged. Run the game with GALLIUM_DRIVER=llvmpipe; the
# driver Mesa picks by itself crashed on the runner.
# usage: ci_mesa.sh FOLDER...
set -e
version=25.0.1
sha256=b19d0904183ca4a68a6a2e28d896fa3f1533cb4408f6ce499f52b25267fcc31f
file="${RUNNER_TEMP:-/tmp}/mesa.7z"
if [ ! -f "$file" ]; then
    curl -fsSL -o "$file" "https://github.com/pal1000/mesa-dist-win/releases/download/$version/mesa3d-$version-release-msvc.7z"
fi
echo "$sha256 *$file" | sha256sum -c -
for folder; do
    7z e -y "-o$folder" "$file" x64/opengl32.dll x64/libgallium_wgl.dll > /dev/null
done
