# Contributing

Keep compiler messages, code comments and documentation in English. Use C17 and keep the strict warning flags enabled. Format C sources with clang-format. Include a small Z reproducer and its expected output, exit status or diagnostic for each change.

Run `make clean && make test`. Frontend checks inspect tokens, AST structure, types and IR. The integration suite runs native binaries and uses readelf to check their format and dependencies.

Run `sh scripts/sanitize.sh` for a clean Clang build with AddressSanitizer and UndefinedBehaviorSanitizer. Use `SAN_CC=gcc` to select GCC. On systems that block LeakSanitizer's ptrace operations, use `ASAN_OPTIONS=detect_leaks=0 sh scripts/sanitize.sh` and report that leak detection was disabled. Rebuild with `make clean && make` to restore normal flags.

Keep platform code in the runtime or target backend. Document changes to the specification and distinguish plans from supported behavior.

## Release checks

Run `make test robustness-test dist-test` to verify Linux integration, malformed input handling and the release archive. Run `make boot-test` with QEMU and `make tarnix-test TARNIX_SRC=/path/to/tarnix-os` when validating the experimental targets. GitHub Actions runs the toolchain, archive, sanitizer and console checks.

## Release notes

Use the official `assets/z-logo.png` in release notes when the platform supports images. Link to the original PNG at the release tag so its colors and design stay consistent. Include the changes for that version and any relevant test or compatibility details.
