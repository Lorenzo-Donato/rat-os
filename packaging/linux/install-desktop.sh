#!/bin/sh
# Adds RatOS to the application menu of the current user (no root needed).
# Undo with: ./install-desktop.sh --remove
# Your saves in ~/.config/ratos are never touched.
set -e
here=$(cd "$(dirname "$0")" && pwd)
apps=${XDG_DATA_HOME:-$HOME/.local/share}/applications
icons=${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor/256x256/apps
if [ "$1" = "--remove" ]; then
    rm -f "$apps/ratos.desktop" "$icons/ratos.png"
    echo "RatOS removed from the menu."
    exit 0
fi
mkdir -p "$apps" "$icons"
cp "$here/ratos.png" "$icons/ratos.png"
sed -e "s|^Exec=.*|Exec=\"$here/ratos\"|" -e "s|^Icon=.*|Icon=$icons/ratos.png|" \
    "$here/ratos.desktop" > "$apps/ratos.desktop"
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$apps" || true
echo "RatOS added to the menu."
