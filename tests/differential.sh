#!/bin/sh
# Every program in tests/c must print the same and return the same on the
# RatVM and with the system's C compiler (under sanitizers), so what the
# game teaches is C and not something that looks like it.
#   differential.sh <ratvm> <cc> <folder>
ratvm=$1; cc=$2; folder=$3
work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT
failed=0; count=0
for f in "$folder"/*.c; do
    name=$(basename "$f" .c)
    # Apple's C library has no threads.h.
    if grep -q '^#include <threads.h>' "$f" && ! echo '#include <threads.h>' | "$cc" -E - >/dev/null 2>&1; then
        echo "skip $name: this compiler has no threads.h"; continue
    fi
    count=$((count + 1))
    if ! "$cc" -std=c17 -w -fsanitize=address,undefined -fwrapv "$f" -o "$work/$name"; then
        echo "FAIL $name: the C compiler refuses it"; failed=1; continue
    fi
    "$work/$name" > "$work/want"; want=$?
    "$ratvm" "$f" > "$work/got"; got=$?
    if [ $want -ne $got ] || ! cmp -s "$work/want" "$work/got"; then
        echo "FAIL $name: exit $want on cc, $got on the RatVM"
        diff "$work/want" "$work/got" | head -10
        failed=1
    fi
done
echo "$count programs compared"
[ $count -gt 0 ] && exit $failed
