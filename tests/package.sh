#!/bin/sh
set -eu

archive=$1
version=$2
work=$(mktemp -d build/dist-test.XXXXXX)
trap 'rm -rf -- "$work"' EXIT
tar -xzf "$archive" -C "$work"

bundle="$work/x-$version-x86_64-linux"
mkdir "$work/ld-path"
ln -s "$(command -v ld)" "$work/ld-path/ld"
test -f "$bundle/LICENSE"
test -f "$bundle/assets/README.md"
test ! -e "$bundle/assets/z-logo.png"
test ! -e "$bundle/bin/zc"
test ! -e "$bundle/docs/history"
test ! -e "$bundle/private"
test "$("$bundle/bin/xc" --version)" = "X Compiler $version
Target: x86_64-linux"
PATH="$work/ld-path" "$bundle/bin/xc" build "$bundle/examples/hello.x" -o "$work/hello"
test "$("$work/hello")" = "Hello, X!
42"
test "$(PATH="$work/ld-path" "$bundle/bin/xc" run "$bundle/examples/inspect.x" -- -42)" = 'Parsed: -42'
printf 'Release archive contains a working compiler, examples and standard library.\n'
