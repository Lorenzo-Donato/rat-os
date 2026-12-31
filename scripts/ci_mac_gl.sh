#!/bin/sh
# For a Mac without a graphics card, as those of the CI: builds
# <out>/gl.dylib and writes <out>/ratos, which starts the game with it.
#   ci_mac_gl.sh <out> <path to ratos>
set -e
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
out=$(cd "$1" && pwd)
game=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
clang -dynamiclib -arch arm64 -arch x86_64 -framework Cocoa -framework OpenGL "$here/ci_mac_gl.m" -o "$out/gl.dylib"
cat > "$out/ratos" <<EOF
#!/bin/sh
export DYLD_INSERT_LIBRARIES="$out/gl.dylib"
exec "$game" "\$@"
EOF
chmod +x "$out/ratos"
