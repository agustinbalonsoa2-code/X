#!/bin/sh
set -eu

kernel=$1
boot_source=$2
output=$3
size=$(wc -c < "$kernel")
sectors=$(((size + 511) / 512))
if [ "$sectors" -lt 1 ] || [ "$sectors" -gt 64 ]; then
    printf 'Boot kernel must fit in 64 sectors. Got %s bytes.\n' "$size" >&2
    exit 1
fi

boot=$(mktemp "$output.boot.XXXXXX")
image=
trap 'rm -f "$boot"; if [ -n "$image" ]; then rm -f "$image"; fi' EXIT
trap 'exit 1' HUP INT TERM
image=$(mktemp "$output.tmp.XXXXXX")
nasm -f bin "-DKERNEL_SECTORS=$sectors" "$boot_source" -o "$boot"
test "$(wc -c < "$boot")" -eq 512
dd if=/dev/zero of="$image" bs=512 count=2048 status=none
dd if="$boot" of="$image" conv=notrunc status=none
dd if="$kernel" of="$image" bs=512 seek=1 conv=notrunc status=none
mv -- "$image" "$output"
