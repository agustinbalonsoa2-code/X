# X Programming Language

**X 1.0.0**

X is an open-source, statically typed systems programming language. Its compiler, `xc`, translates X source files into native x86-64 Linux ELF executables. Generated programs use Linux system calls and require no libc, virtual machine or garbage collector.

X continues the released Z 1.0.0 toolchain. See the [migration guide](docs/migration.md) for legacy projects. X is independent of C^ and Tarnix Linux. Linked-in modules for the independent Tarnix OS kernel are available as an experimental target.

## Build and run

On x86-64 Arch Linux, use a C17 compiler (GCC or Clang), GNU Make, awk, NASM and GNU binutils. The test suite also uses a POSIX shell, grep, cmp and coreutils. The C compiler builds `xc` and NASM assembles its bundled runtime. The installed compiler writes X objects directly and uses GNU LD to link executables.

```sh
make
./xc --version
./xc check examples/hello.x
./xc build examples/hello.x
./examples/hello
```

The program prints two lines.

```text
Hello, X!
42
```

Try a loop and inspect both intermediate files.

```sh
./xc build examples/count.x -o build/count --emit-ir --emit-asm
./build/count
cat build/count.ir
readelf -h -l -d build/count
```

`check` stops after semantic analysis. `build` writes the executable next to the input by removing its final `.x` extension. Use `-o` to choose another path. The optional flags also save `OUTPUT.ir` and a NASM listing at `OUTPUT.asm`. Use `--backend=nasm` to assemble that listing during the build. Output files at those paths are replaced. The destination directory must exist. Run `./xc --help` for usage.

## Release archive

The Linux x86-64 archive contains `bin/xc`, sources for the examples and standard library, documentation and the license. Extract it into a directory you own. The bundled compiler uses glibc 2.34 or newer. Use `bin/xc` from that directory with GNU LD on PATH.

```sh
tar -xzf x-1.0.0-x86_64-linux.tar.gz
cd x-1.0.0-x86_64-linux
bin/xc run examples/hello.x
```

## Command-line programs

```sh
./xc run examples/inspect.x -- -42
printf 'one\ntwo\n' | ./xc run examples/copy.x
./xc run examples/count-lines.x -- README.md
printf 'X' | ./xc run examples/hex.x
./xc run examples/copy-file.x -- README.md build/readme-copy.md
```

`run` compiles a temporary executable, forwards arguments following `--` and returns the program's exit status. It uses the native object writer and GNU LD. Build with `-O0` to inspect IR without constant folding.

## Boot the example console

```sh
make boot-image
make boot-run
```

The image starts a BIOS-based x86-64 console over the QEMU serial terminal. Type `help` for commands and `halt` to end the session.

## Tarnix OS kernel modules

```sh
make tarnix-module
readelf -sWr build/xhello.o
```

The experimental target produces linked-in module objects for Tarnix OS kernel module ABI 1. With a compatible local Tarnix source tree, `make tarnix-test X_TARNIX_SRC=/path/to/tarnix-os` checks registration in QEMU using a temporary build.

## Development

```sh
make test
make clean
make
make install DESTDIR="$PWD/build/stage" PREFIX=/usr
```

The last command stages a local copy under `build/stage/usr/bin`. The default install prefix is `/usr/local`. The compiler embeds the Linux runtime object. Building a X executable requires LD. NASM is also required when using the optional NASM backend. Cleaning removes `build/` and `xc`. Executables written elsewhere remain in place.

## Scope and references

Imports combine source modules in one compilation with a shared namespace. The freestanding target emits objects for custom startup code. The bootable example runs a text console over serial in QEMU. Floating point remains a future milestone. The language and ABI may change.

- [Compatibility policy for 1.x](docs/compatibility.md)
- [Language specification and limits](docs/language.md)
- [Calling C functions](docs/interop.md)
- [Command-line programs and I/O](docs/cli-programs.md)
- [Standard library](std/README.md)
- [Pointers, arrays and structures](docs/memory.md)
- [ELF object files and manual linking](docs/objects.md)
- [Tarnix module ABI and integration](docs/tarnix-modules.md)
- [Bare-metal console and QEMU](docs/bare-metal.md)
- [Compiler and runtime architecture](docs/architecture.md)
- [Contributing and sanitizer tests](CONTRIBUTING.md)
- [Roadmap](ROADMAP.md) and [changelog](CHANGELOG.md)

Development, testing and documentation included assistance from OpenAI Codex.

Released under the [Apache License 2.0](LICENSE).
