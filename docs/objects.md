# ELF object files

X writes x86-64 ELF relocatable objects directly. The object writer requires neither an assembler nor a linker. Use `xc object` to keep the object for inspection or manual linking.

```sh
make
./xc object examples/count.x -o build/count.o
readelf -h -S -s -r build/count.o
objdump -dr -Mintel build/count.o
./xc runtime -o build/runtime.o
ld -m elf_x86_64 -o build/count build/count.o build/runtime.o
./build/count
```

Without `-o`, the compiler writes a sibling object with a `.o` extension. A source file without a `main` function can also produce an object. Functions have `x_`-prefixed symbols under the current System V AMD64 calling convention. This symbol layout is experimental. Programs that use runtime functions carry unresolved references until link time. Link an object with the runtime only when using its Linux startup or built-ins.

`xc build` and `xc run` use direct object generation and GNU LD. The runtime object is preassembled with NASM when building `xc` and embedded in the compiler. `xc runtime` writes a copy of that object. Use `xc build FILE.x --backend=nasm` to select the assembly route. The `--emit-asm` option saves the NASM representation regardless of which backend built the executable.

The compiler runs on little-endian Linux x86-64. Debug information and position-independent executable linking remain outside this release.

## Freestanding objects

Run `xc object FILE.x --target=x86_64-none` to compile without Linux runtime dependencies. Use the same target with `xc check` to validate a source file without generating code. A freestanding object has no implicit entry point. Supply startup code, a linker layout and implementations for any functions declared with `extern func`.

`str_len` and `str_byte` work on both targets. The remaining built-ins require the Linux runtime. On the freestanding target, out-of-bounds array access traps with the x86-64 `ud2` instruction. The platform is responsible for handling faults. Generated code uses the System V AMD64 integer calling convention. The [Tarnix target](tarnix-modules.md) uses the same freestanding execution rules and adds a kernel module descriptor. See the [bootable example](bare-metal.md) for startup code and a linker layout.
