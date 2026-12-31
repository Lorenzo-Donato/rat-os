#!/bin/sh
# Signs RatOS.app and builds RatOS-<version>-macos-universal.dmg from the
# staged tree. Runs on macOS only: codesign, hdiutil and lipo come with it.
#   make-dmg.sh <stage-dir containing RatOS/> <version> <out-dir>
# The signature is ad hoc ("-"): Apple Silicon runs nothing unsigned, but
# without an Apple developer certificate Gatekeeper still asks the player to
# confirm. SIGN_IDENTITY="Developer ID Application: ..." uses a real one.
set -e
stage=$1; version=$2; out=$3
[ -n "$out" ] || { echo "usage: $0 STAGE VERSION OUTDIR" >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$out"
cp -R "$stage/RatOS" "$work/RatOS"
app=$work/RatOS/RatOS.app
for tool in memlab ratvm ratos; do
    lipo "$app/Contents/MacOS/$tool" -verify_arch arm64 x86_64
done
# From the inside out: the signature of the app covers the ones inside it.
for tool in memlab ratvm; do
    codesign --force --sign "${SIGN_IDENTITY:--}" "$app/Contents/MacOS/$tool"
done
codesign --force --sign "${SIGN_IDENTITY:--}" "$app"
codesign --verify --deep --strict "$app"
ln -s /Applications "$work/RatOS/Applications"
image=$out/RatOS-$version-macos-universal.dmg
# hdiutil now and then finds the volume busy, and works on the next try.
for try in 1 2 3; do
    hdiutil create -volname RatOS -srcfolder "$work/RatOS" -format UDZO -ov "$image" && break
    [ $try = 3 ] && exit 1
    sleep 5
done
hdiutil verify -quiet "$image"
echo "wrote $image"
