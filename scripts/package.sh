#!/bin/sh
set -eu

version=$1
output=$2
bundle="x-$version-x86_64-linux"
work=$(mktemp -d build/package.XXXXXX)
archive=
trap 'rm -rf -- "$work"; if [ -n "$archive" ]; then rm -f -- "$archive"; fi' EXIT
trap 'exit 1' HUP INT TERM

install -Dm755 xc "$work/$bundle/bin/xc"
cp -- README.md LICENSE CHANGELOG.md "$work/$bundle/"
cp -R -- assets examples std "$work/$bundle/"
mkdir -p "$work/$bundle/docs/releases"
cp -- docs/*.md "$work/$bundle/docs/"
cp -- docs/releases/*.md "$work/$bundle/docs/releases/"

# Exclude any executables, objects or dumps left beside the example sources.
find "$work/$bundle/examples" -type f \
    ! -name '*.x' ! -name '*.c' ! -name '*.asm' ! -name '*.ld' -delete
tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner \
    -C "$work" -cf "$work/payload.tar" "$bundle"
archive=$(mktemp "$output.XXXXXX")
gzip -n -c "$work/payload.tar" > "$archive"
mv -- "$archive" "$output"
