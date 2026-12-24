#!/bin/sh
# Builds RatOS-<version>-x86_64.AppImage from the staged portable tree.
#   make-appimage.sh <stage-dir containing RatOS/> <version> <out-dir>
# Needs appimagetool (set APPIMAGETOOL, or it is downloaded).
set -e
stage=$1; version=$2; out=$3
[ -n "$out" ] || { echo "usage: $0 STAGE VERSION OUTDIR" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
app=$work/RatOS.AppDir
mkdir -p "$app/usr/bin" "$app/usr/share/doc/ratos" "$out"
cp "$stage/RatOS/ratos" "$stage/RatOS/ratvm" "$stage/RatOS/memlab" "$app/usr/bin/"
cp -r "$stage/RatOS/docs" "$stage/RatOS/licenses" "$app/usr/share/doc/ratos/"
cp "$stage/RatOS/README.md" "$stage/RatOS/BETA_READINESS.md" "$app/usr/share/doc/ratos/"
cp "$stage/RatOS/ratos.png" "$app/ratos.png"
cp "$stage/RatOS/ratos.png" "$app/.DirIcon"
cp "$here/ratos.desktop" "$app/ratos.desktop"
cat > "$app/AppRun" <<'EOF'
#!/bin/sh
# "AppRun ratvm file.c" runs the command-line VM; anything else starts the game.
here=$(dirname "$(readlink -f "$0")")
if [ "$1" = "ratvm" ]; then shift; exec "$here/usr/bin/ratvm" "$@"; fi
exec "$here/usr/bin/ratos" "$@"
EOF
chmod +x "$app/AppRun"
tool=${APPIMAGETOOL:-$work/appimagetool}
if [ -z "$APPIMAGETOOL" ]; then
    curl -fsSL -o "$tool" https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
    chmod +x "$tool"
fi
ARCH=x86_64 "$tool" --appimage-extract-and-run "$app" "$out/RatOS-$version-linux-x86_64.AppImage"
