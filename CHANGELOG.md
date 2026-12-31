# X changelog

## X 1.0.0

- Migrated the stable Z 1.0.0 codebase to the X identity, including `xc`, `.x`, diagnostic prefixes and release artifacts.
- Preserved the Linux language and toolchain behavior, both backends, the experimental console and the Tarnix module target.
- Added a local `zc` compatibility alias and legacy source and import handling.
- Retired the previous logo from current releases. The original artwork remains in the historical Git tags.

## Historical Z releases

### Z 1.0.0

- Declared the documented language and Linux x86-64 toolchain stable for 1.x, with a written compatibility policy.
- Hardened compiler output validation and tested cleanup after failed builds.
- Added a Linux release archive, automated archive checks, malformed-input tests and continuous integration.
- Verified the bare-metal console and the experimental Tarnix module against the release compiler.

### Z 0.9.0

- Added the experimental x86_64-tarnix target for linked-in kernel modules.
- Added ABI 1 descriptors and namespaced module functions to the ELF writer.
- Added a module example, ABI tests and a QEMU integration test against Tarnix OS 0.6.179.

### Z 0.8.0

- Added a BIOS-bootable x86-64 image with a serial console written in Z.
- Added help, version, echo, clear and halt commands, plus basic line editing.
- Added QEMU tests that boot the image, issue commands and verify shutdown.

### Z 0.7.1

- Added the x86_64-none freestanding object target.
- Added runtime-independent string access, signed division and bounds traps for freestanding code.
- Verified that freestanding objects link against externally supplied platform functions.

### Z 0.7.0

- Added direct x86-64 instruction encoding and relocatable ELF64 object generation.
- Made the native backend the default for `build` and `run`, with NASM available as a build option.
- Added `zc object` for relocatable objects and `zc runtime` for manual linking.
- Verified ELF relocations, builds without an assembler on PATH, separately linked objects and equivalence with the NASM backend.

### Z 0.6.2

- Added typed half-open range loops with an immutable counter.
- Added explicit integer and char conversions with fixed-width semantics.
- Added a hexadecimal viewer for files and standard input.

### Z 0.6.1

- Added block reads and writes, exclusive file creation and stderr output.
- Added the `copy_stream` library function and a binary file-copy example.
- Added `else if` branches.

### Z 0.6.0

- Added constant folding and the `-O0` build option.
- Added `zc run`, command-line arguments, byte I/O, read-only files and string access.
- Added `break`, `continue`, text comparison and checked decimal parsing.
- Added runnable examples for parsing arguments, copying stdin and counting line feeds.

### Z 0.5.0

- Added external scalar function declarations and static linking to C object files.
- Verified narrow signed returns, pointer arguments and stack arguments against C.

### Z 0.4.0

- Added integer and bit manipulation modules written in Z.
- Added a standard library example and executable tests for boundary values.

### Z 0.3.0

- Added relative source imports with canonical path deduplication and cycle detection.
- Added source-aware diagnostics and overwrite protection for imported files.

### Z 0.2.0

- Added typed pointers, indirect loads and stores, and bitwise integer operators.
- Added zero-initialized local arrays and structures, checked indexing and aligned field layout.

### Z 0.1.0

- Added the C17 frontend, static type checks, source diagnostics and typed IR.
- Added functions, lexical scopes, integer arithmetic, booleans, byte strings, characters and control flow.
- Added the NASM backend, Linux syscall runtime and ELF64 linking with GNU LD.
- Added check and build commands, assembly and IR dumps, examples and automated tests.
