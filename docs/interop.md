# Calling C functions

Declare the C function with `extern func` and pass an object file at build time. The function name is the linker symbol. Repeat `--link-object` for multiple objects.

```sh
make
cc -std=c17 -ffreestanding -fno-stack-protector -c examples/interop/math.c -o build/math.o
./xc build examples/interop/main.x --link-object build/math.o -o build/interop
./build/interop
```

This example prints 42 followed by -9. The C compiler compiles the C source only. X writes its own ELF object, and GNU LD links the objects into a static executable. Supply C objects whose dependencies can all be resolved during static linking. `xc check` validates the X declarations and calls. Symbol resolution happens during the build.

| X type | C type on x86-64 Linux |
| --- | --- |
| i8, i16, i32, i64 | int8_t, int16_t, int32_t, int64_t |
| u8, u16, u32, u64 | uint8_t, uint16_t, uint32_t, uint64_t |
| isize, usize | intptr_t, uintptr_t |
| bool | _Bool |
| char | uint8_t |
| *T | Pointer to a compatible C type |
| void | void return |

Match the declaration to the C definition, including parameter order, size and signedness. This release supports fixed-arity calls from X to C. X strings and aggregates are excluded from foreign signatures. Variadic calls, exporting X functions to C and dynamic linking remain future work.
