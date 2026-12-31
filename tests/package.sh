#!/bin/sh
set -eu

archive=$1
version=$2
work=$(mktemp -d build/dist-test.XXXXXX)
trap 'rm -rf -- "$work"' EXIT
tar -xzf "$archive" -C "$work"

bundle="$work/z-$version-x86_64-linux"
mkdir "$work/ld-path"
ln -s "$(command -v ld)" "$work/ld-path/ld"
test -f "$bundle/LICENSE"
test -f "$bundle/assets/z-logo.png"
test "$("$bundle/bin/zc" --version)" = "Z Compiler $version
Target: x86_64-linux"
PATH="$work/ld-path" "$bundle/bin/zc" build "$bundle/examples/hello.z" -o "$work/hello"
test "$("$work/hello")" = "Hello, Z!
42"
test "$(PATH="$work/ld-path" "$bundle/bin/zc" run "$bundle/examples/inspect.z" -- -42)" = 'Parsed: -42'
printf 'Release archive contains a working compiler, examples and standard library.\n'
