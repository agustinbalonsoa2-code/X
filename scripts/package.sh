#!/bin/sh
set -eu

version=$1
output=$2
bundle="z-$version-x86_64-linux"
work=$(mktemp -d build/package.XXXXXX)
archive=
trap 'rm -rf -- "$work"; if [ -n "$archive" ]; then rm -f -- "$archive"; fi' EXIT
trap 'exit 1' HUP INT TERM

install -Dm755 zc "$work/$bundle/bin/zc"
cp -- README.md LICENSE CHANGELOG.md "$work/$bundle/"
cp -R -- assets docs examples std "$work/$bundle/"

# Exclude any executables, objects or dumps left beside the example sources.
find "$work/$bundle/examples" -type f \
    ! -name '*.z' ! -name '*.c' ! -name '*.asm' ! -name '*.ld' -delete
tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner \
    -C "$work" -cf "$work/payload.tar" "$bundle"
archive=$(mktemp "$output.XXXXXX")
gzip -n -c "$work/payload.tar" > "$archive"
mv -- "$archive" "$output"
