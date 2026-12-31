#!/bin/sh
set -eu

xc=$PWD/xc
legacy=$PWD/build/compat/zc
work=$(mktemp -d build/compat-test.XXXXXX)
trap 'rm -rf -- "$work"' EXIT
cd "$work"

cat > old.z <<'SRC'
import "number.z";
import "moved.z";
func main(): i32 {
    print(original() + migrated());
    return 5;
}
SRC
printf '%s\n' 'func original(): i32 { return 20; }' > number.z
printf '%s\n' 'func original(): i32 { return 99; }' > number.x
printf '%s\n' 'func migrated(): i32 { return 22; }' > moved.x

test "$("$legacy" --version)" = "$("$xc" --version)"
PATH=/nonexistent "$legacy" check old.z
"$legacy" build old.z
status=0
./old > output || status=$?
test "$status" = 5
test "$(cat output)" = 42
printf '%s\n' 'Legacy alias, legacy sources, exact imports and renamed imports passed.'

cp old.z mixed.x
status=0
"$xc" run mixed.x > output || status=$?
test "$status" = 5
test "$(cat output)" = 42
printf '%s\n' 'An .x entry can import legacy sources.'

printf '%s\n' 'import "only-old.x"; func main(): i32 { return 0; }' > exact.x
printf '%s\n' 'func old(): i32 { return 1; }' > only-old.z
status=0
"$xc" check exact.x 2> err || status=$?
test "$status" = 1
grep -q 'cannot resolve import' err
printf '%s\n' 'An explicit .x import does not silently load a .z file.'

cat > foreign.x <<'SRC'
extern func x_get(): i32;
func main(): i32 { return x_get(); }
SRC
printf '%s\n' 'int x_get(void) { return 23; }' > foreign.c
"${CC:-cc}" -c foreign.c -o foreign.o
"$xc" build foreign.x --link-object foreign.o
status=0
./foreign || status=$?
test "$status" = 23
printf '%s\n' 'A noncolliding x_-prefixed C symbol remains callable.'
