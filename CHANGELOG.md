# Changelog

## 0.6.2

- Added typed half-open range loops with an immutable counter.
- Added explicit integer and char conversions with fixed-width semantics.
- Added a hexadecimal viewer for files and standard input.

## 0.6.1

- Added block reads and writes, exclusive file creation and stderr output.
- Added the `copy_stream` library function and a binary file-copy example.
- Added `else if` branches.

## 0.6.0

- Added constant folding and the `-O0` build option.
- Added `zc run`, command-line arguments, byte I/O, read-only files and string access.
- Added `break`, `continue`, text comparison and checked decimal parsing.
- Added runnable examples for parsing arguments, copying stdin and counting line feeds.

## 0.5.0

- Added external scalar function declarations and static linking to C object files.
- Verified narrow signed returns, pointer arguments and stack arguments against C.

## 0.4.0

- Added integer and bit manipulation modules written in Z.
- Added a standard library example and executable tests for boundary values.

## 0.3.0

- Added relative source imports with canonical path deduplication and cycle detection.
- Added source-aware diagnostics and overwrite protection for imported files.

## 0.2.0

- Added typed pointers, indirect loads and stores, and bitwise integer operators.
- Added zero-initialized local arrays and structures, checked indexing and aligned field layout.

## 0.1.0

- Added the C17 frontend, static type checks, source diagnostics and typed IR.
- Added functions, lexical scopes, integer arithmetic, booleans, byte strings, characters and control flow.
- Added the NASM backend, Linux syscall runtime and ELF64 linking with GNU LD.
- Added check and build commands, assembly and IR dumps, examples and automated tests.
