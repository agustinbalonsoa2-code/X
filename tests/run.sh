#!/bin/sh
set -eu
export LC_ALL=C
dir=$(mktemp -d build/tests.XXXXXX)
trap 'rm -rf "$dir"' EXIT
xc=$PWD/xc
cp examples/*.x "$dir/"
cd "$dir"
count=0
passed() {
    count=$((count+1))
    echo "ok $count - $1"
}
run() {
    status=0
    "./$1" > actual || status=$?
    test "$status" = "$2"
    printf '%s' "$3" > expected
    cmp expected actual
    passed "$1"
}
reject() {
    printf '%s\n' "$1" > invalid.x
    status=0
    "$xc" check invalid.x 2>err || status=$?
    test "$status" = 1
    grep -F 'error[X' err >/dev/null
    grep -F "$2" err >/dev/null
    grep -F 'invalid.x:' err >/dev/null
    grep -F '^' err >/dev/null
    passed "reject $2"
}
test "$("$xc" --version)" = 'X Compiler 1.0.0
Target: x86_64-linux'
"$xc" --help > help
grep -q 'xc build' help
passed CLI
PATH=/nonexistent "$xc" check hello.x
test ! -e hello
passed check
"$xc" build hello.x
run hello 0 'Hello, X!
42
'
"$xc" build count.x -o counter --emit-ir --emit-asm
grep -q 'call add' counter.ir
grep -q 'call x_add' counter.asm
run counter 0 '0
1
2
three
4
'
for exe in hello counter; do
    readelf -h "$exe" > header
    grep -q ELF64 header
    grep -q 'X86-64' header
    grep -q EXEC header
    readelf -l "$exe" > segments
    readelf -d "$exe" > dynamic
    if grep -E 'INTERP|DYNAMIC' segments || grep -q NEEDED dynamic; then exit 1; fi
    passed "static ELF64 $exe"
done
cat > math.x <<'Z'
func main(): i32 {
    print(2+3*4-5);
    print((2+3)*4);
    print(9-3-1);
    print(-17/5);
    print(-17%5);
    print(!false && 2<3 && 3<=3 && 4>1 && 5>=5 && 1!=2 || false);
    print(false && 1 / 0 == 1);
    print(true || 1 / 0 == 1);
    return 37;
}
Z
"$xc" build math.x
run math 37 '9
20
5
-3
-2
true
false
true
'
cat > widths.x <<'Z'
const MIN: i64 = -9223372036854775808;
func main(): i32 {
    var a:i8=127; var b:i16=-32768; var c:i32=-2147483648;
    var d:u8=255; var e:u16=65535; var f:u32=4294967295;
    var g:u64=18446744073709551615;
    var h:usize=2; var i:isize=-1;
    print(a+1); print(b); print(c); print(MIN); print(MIN / -1);
    print(1+d); print(e); print(f); print(g); print(g / 2); print(g > 1);
    print(h); print(i);
    return 0;
}
Z
"$xc" build widths.x
run widths 0 '-128
-32768
-2147483648
-9223372036854775808
-9223372036854775808
0
65535
4294967295
18446744073709551615
9223372036854775807
true
2
-1
'
cat > calls.x <<'Z'
func main(): i32 {
    const a:i32=fact(5);
    { var a:char='Z'; print(a); }
    print(a);
    print(sum(1,2,3,4,5,fact(3),7,8));
    show("first\nsecond", true);
    exit(23);
}
func fact(x:i32):i32 {
    if x==0 { return 1; } else { return x * fact(x-1); }
}
func sum(a:i32,b:i32,c:i32,d:i32,e:i32,f:i32,g:i32,h:i32):i32 {
    return a+b+c+d+e+f+g+h;
}
func show(s:str,ok:bool):void { if ok {print(s);} return; }
Z
"$xc" build calls.x -o 'with space'
run 'with space' 23 'Z
120
36
first
second
'
reject 'func main():i32 { return 0 }' "expected ';'"
reject 'func main():i32 { return "x"; }' 'Expected i32, found str'
reject 'func main():i32 { const x:i32=0; x=1; return x; }' 'mutable'
reject 'func main():i32 { {var x:i32=0;} return x; }' 'unknown name'
reject 'func main():i32 { var x:i8=128; return 0; }' 'out of range'
reject 'func main():i32 { if 1 {return 0;} return 1; }' 'Expected bool'
reject 'func main():i32 { print(); return 1; }' 'one argument'
reject 'func main():i32 { if false {return 1;} }' 'without returning'
reject 'func main():i32 { main(1); return 0; }' 'wrong number'
reject 'func main():i32 { var x:i8=1; var x:i8=2; return 0; }' 'duplicate'
reject 'func main():i32 { return 0; } /*' 'unterminated comment'
reject 'func main():i32 { print("abc' 'unterminated literal'
reject 'func main():i32 { @ }' 'unexpected character'
reject 'func main():i32 { return 1 +
    ; }' 'invalid.x:2:5'
reject 'func main():i32 { var x:f32=1; return 0; }' 'unknown type'
reject 'func main():i32 { var x:u64=18446744073709551616; return 0; }' 'out of range'
reject 'func main():i32 { return print(1); }' 'found void'
reject 'func main():i32 { return 1; ' "expected '}'"
reject 'func main():i32 { print("\q"); return 0; }' 'invalid escape'
reject 'func main():i32 { return 1.5; }' 'expected identifier'
reject "$(awk 'BEGIN {printf "func main():i32{return ";for(i=0;i<5000;i++)printf "("}')" 'nesting limit'
reject "$(awk 'BEGIN {printf "func main():i32{return 1";for(i=0;i<5000;i++)printf "+1"}')" 'expression too deep'
cat > bytes.x <<'Z'
func main(): i32 {
    print("a\0b");
    print("");
    print("Z ☀");
    return 0;
}
Z
"$xc" build bytes.x --emit-ir
./bytes > actual
printf 'a\000b\n\nZ ☀\n' > expected
cmp expected actual
test -s bytes.ir
test ! -e bytes.asm
passed "byte strings and standalone IR emission"
cp hello.x original
if "$xc" build hello.x -o hello.x 2>err; then exit 1; fi
cmp original hello.x
grep -q 'refusing to overwrite' err
passed "source preservation"
if PATH=/nonexistent "$xc" build hello.x --backend=nasm -o missing 2>err; then exit 1; fi
test ! -e missing
grep -q nasm err
passed "assembler failure"
cat > bitwise.x <<'Z'
func main(): i32 {
    var x: u8 = 129;
    print(1 | 2 ^ 3 & 6);
    print(x << 9);
    print(x >> 1);
    print(-4 >> 1);
    print(~x);
    return 0;
}
Z
"$xc" build bitwise.x
run bitwise 0 '1
2
64
-2
126
'
reject 'func main():i32 { print(~true); return 0; }' 'integer operand'
cat > pointer.x <<'Z'
func write(dst: **i16): void { **dst = -24; }
func main(): i32 {
    var x: i16 = 2;
    var p: *i16 = &x;
    write(&p);
    print(*p);
    print(p == &x);
    x = 9;
    print(*p);
    return 0;
}
Z
"$xc" build pointer.x --emit-ir
grep -q 'store i16' pointer.ir
run pointer 0 '-24
true
9
'
reject 'func main():i32 { const v:i32=0; print(&v); return 0; }' 'mutable variable'
reject 'func main():i32 { return *1; }' 'pointer to dereference'
reject 'func main():i32 { var v:i32=0; var p:*u32=&v; return 0; }' 'Expected *u32, found *i32'
cat > layout.x <<'Z'
struct Link {
    flag: u8;
    number: i32;
    next: *Link;
    cells: [3]i16;
    text: str;
}
func set(p: *[3]i16): void {
    (*p)[1] = -4;
}
func main(): i32 {
    var rows: [2]Link;
    var i: i32 = 1;
    rows[i].flag = 7;
    rows[i].number = -100;
    rows[0].next = &rows[i];
    set(&rows[i].cells);
    print((*rows[0].next).number);
    print(rows[i].flag);
    print(rows[i].cells[0]);
    print(rows[i].cells[1]);
    print(rows[i].text);
    print(rows[0].number);
    var narrow: i8 = -2;
    var p: *i8 = &narrow;
    *p = 5;
    print(narrow);
    return 0;
}
Z
"$xc" build layout.x --emit-ir
grep -q 'index_address' layout.ir
run layout 0 '-100
7
0
-4

0
5
'
for index in -1 2; do
    printf 'func main(): i32 { var a: [2]i32; return a[%s]; }\n' "$index" > bounds.x
    "$xc" build bounds.x
    run bounds 70 ''
done
reject 'struct S { x: S; } func main(): i32 { return 0; }' 'complete value type'
reject 'struct S { x: i32; x: u64; } func main(): i32 { return 0; }' 'duplicate field'
reject 'func main():i32 { var a:[0]i8; return 0; }' 'array length out of range'
reject 'func main():i32 { var a:[1048576]i64; return 0; }' 'array is too large'
reject 'func main():i32 { var a:[2]i32; return a[true]; }' 'index must be an integer'
reject 'func f(a:[2]i32):void {} func main():i32 { return 0; }' 'passed by pointer'
reject 'struct S{x:i32;} func main():i32{var s:S; return s.y;}' 'unknown field'
mkdir -p modules/nested
cat > modules/core.x <<'Z'
struct Result { value:i32; }
const MODULE_VALUE: i32 = 21;
func twice(x:i32):i32 { return x * 2; }
Z
cat > modules/nested/helper.x <<'Z'
import "../core.x";
func answer(): i32 { return twice(MODULE_VALUE); }
Z
cat > modules.x <<'Z'
import "modules/nested/helper.x";
import "./modules/core.x";
import "modules/types.x";
func main(): i32 {
    var answer_record: Result;
    var tag: Tag;
    tag.code = 7;
    answer_record.value = answer();
    print(answer_record.value);
    print(tag.code);
    return 0;
}
Z
printf 'struct Tag { code:u8; }\n' > modules/types.x
"$xc" check modules.x
"$xc" build modules.x -o module-app
run module-app 0 '42
7
'
if "$xc" build modules.x -o modules/core.x 2>err; then exit 1; fi
grep -q 'refusing to overwrite' err
passed "imported source preservation"
printf 'import "../modules.x";\n' > modules/types.x
if "$xc" check modules.x 2>err; then exit 1; fi
grep -F 'modules/types.x:1:' err >/dev/null
grep -F 'cyclic import' err >/dev/null
passed "module cycle diagnostic"
printf 'struct Tag { code:u8; } func broken():i32 { return "wrong"; }\n' > modules/types.x
if "$xc" check modules.x 2>err; then exit 1; fi
grep -F 'modules/types.x:1:' err >/dev/null
grep -F 'Expected i32, found str' err >/dev/null
passed "imported source diagnostics"
reject 'import "modules/missing.x"; func main():i32 { return 0; }' 'cannot resolve import'
reject 'import "/tmp/module.x"; func main():i32 { return 0; }' 'relative .x import path'
reject 'import "modules/a\0.x"; func main():i32 { return 0; }' 'relative .x import path'
mkdir -p library-example std
cp "${xc%/*}/examples/stdlib.x" library-example/
cp "${xc%/*}"/std/*.x std/
"$xc" build library-example/stdlib.x -o stdlib
run stdlib 0 '100
6
8
9223372036854775808
'
cat > library-edges.x <<'Z'
import "std/integers.x";
import "std/bits.x";
func main(): i32 {
    print(min_i32(-2147483648, 2147483647));
    print(max_i32(-2147483648, 2147483647));
    print(clamp_i32(0, 10, 2));
    print(clamp_i32(5, 10, 2));
    print(gcd_u64(0, 0));
    print(gcd_u64(18446744073709551615, 0));
    print(popcount_u64(0));
    print(popcount_u64(18446744073709551615));
    print(rotate_left_u64(9223372036854775808, 1));
    print(rotate_left_u64(64, 64));
    print(rotate_right_u64(64, 0));
    print(rotate_right_u64(2, 65));
    return 0;
}
Z
"$xc" build library-edges.x
run library-edges 0 '-2147483648
2147483647
2
5
0
18446744073709551615
0
64
1
64
64
1
'
mkdir -p interop
cp "${xc%/*}"/examples/interop/* interop/
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror -ffreestanding -fno-stack-protector -c interop/math.c -o 'interop/math object.o'
"$xc" check interop/main.x
if "$xc" build interop/main.x -o unresolved 2>err; then exit 1; fi
test ! -e unresolved
grep -q c_add err
passed "unresolved foreign symbol"
cat > interop/abi.c <<'C'
#include <stdbool.h>
#include <stdint.h>
uint64_t c_abi(int8_t a, uint16_t b, int32_t c, bool d, int64_t e,
               uint64_t f, int8_t g, uint32_t h, int16_t i) {
  return a == -2 && b == 65000 && c == -90000 && d && e == -5 &&
         f == 18446744073709551615ULL && g == -7 && h == 80000 && i == -9
             ? f : 0;
}
C
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror -ffreestanding -fno-stack-protector -c interop/abi.c -o interop/abi.o
sed -i '/func main()/i extern func c_abi(a:i8,b:u16,c:i32,d:bool,e:i64,f:u64,g:i8,h:u32,i:i16):u64;' interop/main.x
sed -i '/return 0;/i\    print(c_negate(1));\n    print(c_abi(-2,65000,-90000,true,-5,18446744073709551615,-7,80000,-9));' interop/main.x
"$xc" build interop/main.x -o c-interop --link-object 'interop/math object.o' --link-object interop/abi.o --emit-ir
grep -q 'foreign call c_abi' c-interop.ir
run c-interop 0 '42
-9
-1
18446744073709551615
'
readelf -d c-interop > dynamic
if grep -q NEEDED dynamic; then exit 1; fi
passed "C interoperability stays static"
cp 'interop/math object.o' original-object
if "$xc" build interop/main.x -o 'interop/math object.o' --link-object 'interop/math object.o' 2>err; then exit 1; fi
cmp 'interop/math object.o' original-object
grep -q 'refusing to overwrite link input' err
passed "link object preservation"
reject 'extern func f(s:str):void; func main():i32{return 0;}' 'scalar C-compatible'
reject 'extern func x_main():i32; func main():i32{return 0;}' 'conflicts with a compiler symbol'
cat > folded.x <<'Z'
func main(): i32 {
    var byte: i8 = -(127 + 1);
    print(byte);
    print(2 + 3 * 4);
    print(-6 < -3 && true);
    return 0;
}
Z
"$xc" build folded.x --emit-ir
"$xc" build folded.x -o unfolded --emit-ir -O0
run folded 0 '-128
14
true
'
run unfolded 0 '-128
14
true
'
grep -q 'i32 14' folded.ir
grep -Fq '* i32' unfolded.ir
if grep -Fq '* i32' folded.ir; then exit 1; fi
passed "constant folding reduces IR"
cp "${xc%/*}/examples/inspect.x" library-example/
"$xc" run library-example/inspect.x -- -2147483648 > actual
printf 'Parsed: -2147483648\n' > expected
cmp expected actual
test ! -e library-example/inspect
passed "run passes arguments and leaves no executable"
status=0
"$xc" run library-example/inspect.x -- +2147483648 > actual || status=$?
test "$status" = 2
grep -Fq 'Expected a signed 32-bit decimal integer' actual
passed "run propagates failure status"
printf 'a\000b\377\r\n' > input
"$xc" run copy.x < input > actual
cmp input actual
passed "binary stdin and stdout"
cat > arguments.x <<'Z'
import "std/text.x";
func main(): i32 {
    print(argc());
    print(arg(0));
    print(text_equal(arg(1), "two words"));
    print(text_equal(arg(2), ""));
    print(text_equal(arg(9), ""));
    print(str_byte("a\0b", 1));
    print(str_byte("x", 1));
    print(arg(1));
    print(put_byte(-1));
    print(put_byte(256));
    var result: i32 = 7;
    print(parse_i32("-", &result));
    print(parse_i32("a42", &result));
    print(parse_i32("-2147483649", &result));
    print(result);
    print(parse_i32("+2147483647", &result));
    print(result);
    return 0;
}
Z
"$xc" run arguments.x -- "two words" "" > actual
printf '%s\n' 3 arguments.x true true true 0 -1 'two words' false false false false false 7 true 2147483647 > expected
cmp expected actual
passed "argument and text boundaries"
reject 'func main():i32 { arg(true); return 0; }' 'Expected usize, found bool'
reject 'func main():i32 { read_byte(1); return 0; }' 'expected 0 arguments'
printf 'one\ntwo\000\n\377' > 'example file.txt'
"$xc" run count-lines.x -- 'example file.txt' > actual
printf '2\n' > expected
cmp expected actual
passed "read-only file with space and binary data"
status=0
"$xc" run count-lines.x -- 'missing file.txt' > actual || status=$?
test "$status" = 1
grep -Fq 'Unable to open file' actual
passed "file open failure"
cat > loops.x <<'Z'
func main(): i32 {
    var outer: i32 = 0;
    var count: i32 = 0;
    while outer < 3 {
        outer = outer + 1;
        var inner: i32 = 0;
        while true {
            inner = inner + 1;
            if inner > 3 { break; }
            if inner == 2 { continue; }
            count = count + 1;
        }
        if outer == 2 { continue; }
        print(outer);
    }
    print(count);
    print(open_read("example file.txt\0suffix"));
    print(read_file_byte(-1));
    print(close_file(-1));
    return 0;
}
Z
"$xc" build loops.x
run loops 0 '1
3
6
-1
-2
false
'
reject 'func main():i32 { break; return 0; }' 'requires an enclosing loop'
reject 'func main():i32 { continue; return 0; }' 'requires an enclosing loop'
cp "${xc%/*}/std/io.x" std/
cp copy-file.x library-example/
{
    printf 'first\000line\377\n'
    dd if=/dev/zero bs=4096 count=3 2>/dev/null
    printf 'last line\n'
} > 'binary source'
"$xc" run library-example/copy-file.x -- 'binary source' 'binary copy' > actual 2>err
test ! -s actual
test ! -s err
cmp 'binary source' 'binary copy'
passed "block copy preserves binary data"
"$xc" run library-example/copy-file.x -- /dev/null empty-copy
test ! -s empty-copy
passed "block copy handles empty input"
status=0
"$xc" run library-example/copy-file.x -- empty-copy 'binary copy' > actual 2>err || status=$?
test "$status" = 1
test ! -s actual
grep -Fq 'Could not create destination' err
cmp 'binary source' 'binary copy'
passed "block copy preserves existing destinations"
cat > blockio.x <<'Z'
import "std/io.x";
func main(): i32 {
    var byte: [1]u8;
    if read_block(0, &byte[0], -1) != -1 { return 7; }
    else if write_block(1, &byte[0], -1) != -1 { return 8; }
    else if read_block(-1, &byte[0], 1) != -1 { return 9; }
    else if write_block(-1, &byte[0], 1) != -1 { return 10; }
    else if !copy_stream(0, 1) { return 11; }
    else { return 0; }
}
Z
"$xc" run blockio.x < 'binary source' > actual
cmp 'binary source' actual
passed "block I/O with stdin, stdout and invalid requests"
reject 'func main():i32{var x:i32=0; return read_block(0,&x,1);}' 'Expected *u8, found *i32'
reject "$(awk 'BEGIN {printf "func main():i32 { if false {} ";for(i=0;i<500;i++)printf "else if false {} ";printf "return 0;}"}')" 'nesting limit'
cat > ranges.x <<'Z'
func bound(calls: *i32, value: i32): i32 {
    *calls = *calls * 10 + value;
    return value;
}
func main(): i32 {
    var calls: i32 = 0;
    var upper: i32 = 4;
    for i: i32 in bound(&calls, 1) .. bound(&calls, upper) {
        upper = 1;
        if i == 2 { continue; }
        print(i);
    }
    print(calls);
    for j: i32 in 3 .. 1 { return 42; }
    for j: i32 in 2 .. 2 { return 43; }
    for k: i8 in -2 .. 1 { print(k); }
    for a: usize in 0 .. 2 {
        for b: u8 in 254 .. 255 { print(b); break; }
    }
    for b: u64 in 18446744073709551614 .. 18446744073709551615 {
        print(b);
    }
    return 0;
}
Z
"$xc" build ranges.x
run ranges 0 '1
3
14
-2
-1
0
254
254
18446744073709551614
'
cat > casts.x <<'Z'
func main(): i32 {
    var small: i8 = -1;
    var large: u64 = 18446744073709551615;
    print(small as u64);
    print(large as i64);
    print(255 as i8 as i32);
    print(-1 as u8 + 0);
    print('A' as u8 + 1);
    print((64 + 2) as char);
    print(large as u8 == 255);
    return 0;
}
Z
"$xc" build casts.x
"$xc" build casts.x -O0 -o casts-unoptimized --emit-ir
for executable in casts casts-unoptimized; do
    run "$executable" 0 '18446744073709551615
-1
-1
255
66
B
true
'
done
grep -q 'as i8' casts-unoptimized.ir
reject 'func main():i32{for i:bool in false .. true {} return 0;}' 'range variable must have an integer type'
reject 'func main():i32{for i:i32 in 0 .. 2 { i = 9; } return 0;}' 'expected a mutable variable'
reject 'func main():i32{for i:i32 in 0 .. 2 {} return i;}' 'unknown name'
reject 'func main():i32{for i:i32 in 0 2 {} return 0;}' "expected '..'"
reject 'func main():i32{return "abc" as i32;}' 'conversion requires integer or char types'
reject 'func main():i32{var v:i32=0; var p:*i32=1 as *i32; return v;}' 'conversion requires integer or char types'
printf '\000\001\177\200\377A' | "$xc" run hex.x >actual
printf '00 01 7f 80 ff 41\n' >expected
cmp expected actual
passed "hex converts piped binary bytes"
printf '0123456789ABCDEFG' > hex-input
"$xc" run hex.x -- hex-input >actual
printf '%s\n' '30 31 32 33 34 35 36 37 38 39 41 42 43 44 45 46' '47' >expected
cmp expected actual
passed "hex formats a file across line boundaries"
# Restrict PATH so the compiler cannot invoke NASM or any other assembler.
mkdir -p linker-only
ln -s "$(command -v ld)" linker-only/ld
PATH="$PWD/linker-only" "$xc" build count.x -o no-nasm --emit-asm
test -s no-nasm.asm
run no-nasm 0 '0
1
2
three
4
'
PATH=/nonexistent "$xc" object count.x --emit-ir
PATH=/nonexistent "$xc" object count.x -o deterministic.o
cmp count.o deterministic.o
test -s count.o.ir
readelf -h count.o > header
grep -Eq 'Type: +REL' header
grep -q 'X86-64' header
readelf -SW count.o > sections
grep -q '\.note\.GNU-stack' sections
readelf -sW count.o > symbols
grep -q 'x_main' symbols
readelf -rW count.o > relocations
grep -q 'R_X86_64_PC32.*\.rodata' relocations
grep -q 'R_X86_64_PLT32.*__xrt_rt_str' relocations
grep -q 'R_X86_64_PLT32.*x_add' relocations
passed "standalone ELF64 object without assembler or linker"
PATH=/nonexistent "$xc" runtime -o runtime.o
ld -m elf_x86_64 -o manual count.o runtime.o
run manual 0 '0
1
2
three
4
'
readelf -lW manual > segments
grep -q GNU_STACK segments
if grep -E 'GNU_STACK.*RWE|INTERP|DYNAMIC' segments; then exit 1; fi
passed "manually linked executable has no interpreter or executable stack"
cat > object-library.x <<'Z'
func triple(n: i32): i32 { return n * 3; }
Z
PATH=/nonexistent "$xc" object object-library.x
cat > object-caller.c <<'C'
#include <stdint.h>
extern int32_t x_triple(int32_t n);
int main(void) { return x_triple(-14) == -42 ? 0 : 1; }
C
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror object-caller.c object-library.o -o object-caller
run object-caller 0 ''
cp count.x preserved-source
if "$xc" object count.x -o count.x 2>err; then exit 1; fi
cmp count.x preserved-source
grep -q 'refusing to overwrite' err
passed "object emission protects source"
for source in count math widths pointer layout ranges casts; do
    "$xc" build "$source.x" --backend=nasm -O0 -o nasm-exe
    "$xc" build "$source.x" -O0 -o native-exe
    native_status=0
    nasm_status=0
    ./native-exe > native-output || native_status=$?
    ./nasm-exe > nasm-output || nasm_status=$?
    test "$native_status" = "$nasm_status"
    cmp native-output nasm-output
    passed "native and NASM backends agree on $source"
done
"$xc" build interop/main.x --backend=nasm --link-object 'interop/math object.o' --link-object interop/abi.o -o nasm-c-interop
run nasm-c-interop 0 '42
-9
-1
18446744073709551615
'
cat > standalone.x <<'Z'
extern func platform_bias(value: i32): i32;
func divide(left: i64, right: i64): i64 { return left / right; }
func remainder(left: i64, right: i64): i64 { return left % right; }
func sample(index: i32): i32 {
    var values: [2]i32;
    values[1] = 38;
    return platform_bias(values[index]);
}
func strings(): bool {
    var empty: [1]str;
    return str_len("Z\0x") == 3 && str_byte("Z\0x", 1) == 0 &&
           str_byte("Z\0x", 2) == 120 && str_byte("Z\0x", 3) == -1 &&
           str_len(empty[0]) == 0 && str_byte(empty[0], 0) == -1;
}
Z
PATH=/nonexistent "$xc" check standalone.x --target=x86_64-none
PATH=/nonexistent "$xc" object standalone.x --target=x86_64-none -o standalone.o
nm -u standalone.o > symbols
test "$(awk '{print $NF}' symbols)" = platform_bias
passed "freestanding object has only declared platform dependency"
cat > standalone-caller.c <<'C'
#include <stdint.h>
#include <stdbool.h>
#include <signal.h>
#include <stdlib.h>
extern int64_t x_divide(int64_t left, int64_t right);
extern int64_t x_remainder(int64_t left, int64_t right);
extern int32_t x_sample(int32_t index);
extern bool x_strings(void);
int32_t platform_bias(int32_t n) { return n + 4; }
static void trapped(int sig) { _Exit(sig == SIGILL ? 42 : 99); }
int main(int argc, char **argv) {
    (void)argv;
    if (argc > 1) {
        if (signal(SIGILL, trapped) == SIG_ERR) return 99;
        return x_sample(-1);
    }
    return !(x_sample(1) == 42 && x_strings() &&
             x_divide(INT64_MIN, -1) == INT64_MIN && x_remainder(INT64_MIN, -1) == 0 &&
             x_divide(-17, 5) == -3 && x_remainder(-17, 5) == -2);
}
C
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror standalone-caller.c standalone.o -o standalone-caller
run standalone-caller 0 ''
status=0
./standalone-caller trap || status=$?
test "$status" = 42
passed "freestanding bounds fault traps"
if PATH=/nonexistent "$xc" object hello.x --target=x86_64-none -o rejected.o 2>err; then exit 1; fi
grep -Fq "'print' requires the Linux runtime" err
test ! -e rejected.o
passed "freestanding rejects Linux builtins"
mkdir -p tarnix-fixture
cp "${xc%/*}/examples/tarnix-module/hello.x" tarnix-fixture/hello.x
cat > tarnix-fixture/decline.x <<'Z'
func log_message(text: str): bool { return str_len(text) != 0; }
func module_init(): bool { return log_message(""); }
Z
PATH=/nonexistent "$xc" check tarnix-fixture/hello.x --target=x86_64-tarnix
PATH=/nonexistent "$xc" object tarnix-fixture/hello.x --target=x86_64-tarnix --module-name xhello -o tarnix-fixture/hello.o
PATH=/nonexistent "$xc" object tarnix-fixture/decline.x --target=x86_64-tarnix --module-name decline -o tarnix-fixture/decline.o
readelf -sW tarnix-fixture/hello.o > symbols
grep -Eq '24 +OBJECT +GLOBAL .*x_module_xhello' symbols
readelf -rW tarnix-fixture/hello.o > relocations
grep -Eq 'R_X86_64_64.*\.rodata' relocations
grep -Eq 'R_X86_64_64.*__xmod_xhello\.module_init' relocations
nm -u tarnix-fixture/hello.o > undefined
test "$(awk '{print $NF}' undefined)" = console_put
passed "Tarnix module exports ABI descriptor without Linux dependencies"
cat > tarnix-fixture/descriptor.c <<'C'
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
struct kernel_module {
  uint32_t abi;
  const char *name;
  bool (*initialize)(void);
};
extern const struct kernel_module x_module_xhello;
extern const struct kernel_module x_module_decline;
void console_put(char byte) { putchar(byte); }
int main(void) {
  if (x_module_xhello.abi != 1 || x_module_decline.abi != 1 ||
      strcmp(x_module_xhello.name, "xhello") ||
      strcmp(x_module_decline.name, "decline") ||
      !x_module_xhello.initialize() || x_module_decline.initialize())
    return 1;
  return 0;
}
C
"${CC:-cc}" -std=c17 -Wall -Wextra -Werror tarnix-fixture/descriptor.c tarnix-fixture/hello.o tarnix-fixture/decline.o -no-pie -o module-descriptor
run module-descriptor 0 'X kernel module initialized.
'
status=0
"$xc" object tarnix-fixture/hello.x --target=x86_64-tarnix -o missing-name.o 2>err || status=$?
test "$status" = 2
grep -Fq -- '--module-name is required' err
test ! -e missing-name.o
passed "Tarnix module requires an explicit name"
status=0
"$xc" object tarnix-fixture/hello.x --target=x86_64-tarnix --module-name 'invalid-name' -o invalid-name.o 2>err || status=$?
test "$status" = 2
grep -q 'ASCII identifier' err
test ! -e invalid-name.o
passed "Tarnix module name validation"
for source in 'func main(): i32 { return 0; }' 'func module_init(): i32 { return 0; }' 'extern func module_init(): bool;'; do
    printf '%s\n' "$source" > bad-module.x
    status=0
    "$xc" check bad-module.x --target=x86_64-tarnix 2>err || status=$?
    test "$status" = 1
    grep -Fq 'expected func module_init(): bool for Tarnix ABI 1' err
done
passed "Tarnix rejects missing, external and mistyped initializers"
# Discover unusable destinations before publishing any of the requested files.
mkdir blocked-output blocked-sidecar.asm
printf 'old assembly\n' > blocked-output.asm
cp blocked-output.asm preserved-asm
if "$xc" build hello.x -o blocked-output --emit-asm 2>err; then exit 1; fi
cmp blocked-output.asm preserved-asm
grep -Fq 'expected a regular output file' err
printf 'previous executable\n' > blocked-sidecar
cp blocked-sidecar preserved-executable
if "$xc" build hello.x -o blocked-sidecar --emit-asm 2>err; then exit 1; fi
cmp blocked-sidecar preserved-executable
grep -Fq 'expected a regular output file' err
mkfifo blocked-fifo
if "$xc" runtime -o blocked-fifo 2>err; then exit 1; fi
test -p blocked-fifo
grep -Fq 'expected a regular output file' err
passed "unusable destinations preserve all existing outputs"
mkdir empty-path
printf 'old executable\n' > failed-link
printf 'old IR\n' > failed-link.ir
cp failed-link preserved-executable
cp failed-link.ir preserved-ir
status=0
PATH="$PWD/empty-path" "$xc" build hello.x -o failed-link --emit-asm --emit-ir 2>err || status=$?
test "$status" = 1
cmp failed-link preserved-executable
cmp failed-link.ir preserved-ir
test ! -e failed-link.asm
test "$(find . -maxdepth 1 -name 'failed-link.*' -print)" = './failed-link.ir'
grep -Fq 'ld failed' err
passed "failed linker preserves outputs and removes temporary files"
echo "$count integration checks passed"
