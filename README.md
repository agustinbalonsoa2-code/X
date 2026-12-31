# Z 1.0.0

<img src="assets/z-logo.png" alt="Official Z Programming Language logo" width="160">

Z is an open-source, statically typed systems programming language. Its compiler, `zc`, translates Z source files into native x86-64 Linux ELF executables. Generated programs use Linux system calls and require no libc, virtual machine or garbage collector.

Z is independent of C^ and Tarnix Linux. Linked-in modules for the independent Tarnix OS kernel are available as an experimental target.

## Build and run

On x86-64 Arch Linux, use a C17 compiler (GCC or Clang), GNU Make, awk, NASM and GNU binutils. The test suite also uses a POSIX shell, grep, cmp and coreutils. The C compiler builds `zc` and NASM assembles its bundled runtime. The installed compiler writes Z objects directly and uses GNU LD to link executables.

```sh
make
./zc --version
./zc check examples/hello.z
./zc build examples/hello.z
./examples/hello
```

The program prints two lines.

```text
Hello, Z!
42
```

Try a loop and inspect both intermediate files.

```sh
./zc build examples/count.z -o build/count --emit-ir --emit-asm
./build/count
cat build/count.ir
readelf -h -l -d build/count
```

`check` stops after semantic analysis. `build` writes the executable next to the input by removing its final `.z` extension. Use `-o` to choose another path. The optional flags also save `OUTPUT.ir` and a NASM listing at `OUTPUT.asm`. Use `--backend=nasm` to assemble that listing during the build. Output files at those paths are replaced. The destination directory must exist. Run `./zc --help` for usage.

## Release archive

The Linux x86-64 archive contains `bin/zc`, sources for the examples and standard library, documentation and the license. Extract it into a directory you own. The bundled compiler uses glibc 2.34 or newer. Use `bin/zc` from that directory with GNU LD on PATH.

```sh
tar -xzf z-1.0.0-x86_64-linux.tar.gz
cd z-1.0.0-x86_64-linux
bin/zc run examples/hello.z
```

## Command-line programs

```sh
./zc run examples/inspect.z -- -42
printf 'one\ntwo\n' | ./zc run examples/copy.z
./zc run examples/count-lines.z -- README.md
printf 'Z' | ./zc run examples/hex.z
./zc run examples/copy-file.z -- README.md build/readme-copy.md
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
readelf -sWr build/zhello.o
```

The experimental target produces linked-in module objects for Tarnix OS kernel module ABI 1. With a compatible local Tarnix source tree, `make tarnix-test TARNIX_SRC=/path/to/tarnix-os` checks registration in QEMU using a temporary build.

## Development

```sh
make test
make clean
make
make install DESTDIR="$PWD/build/stage" PREFIX=/usr
```

The last command stages a local copy under `build/stage/usr/bin`. The default install prefix is `/usr/local`. The compiler embeds the Linux runtime object. Building a Z executable requires LD. NASM is also required when using the optional NASM backend. Cleaning removes `build/` and `zc`. Executables written elsewhere remain in place.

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
