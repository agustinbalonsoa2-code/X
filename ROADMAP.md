# Z roadmap

These milestones are tentative. Versions 0.1.0 through 0.7.1 are implemented.

| Version | Goal |
| --- | --- |
| 0.1.0 | Basic native compiler for x86-64 Linux |
| 0.2.0 | Pointers, arrays and structures |
| 0.3.0 | Modules and imports |
| 0.4.0 | Expanded standard library |
| 0.5.0 | Calls to C through statically linked objects |
| 0.6.0 | Initial optimization and tools for command-line programs |
| 0.6.1 | Binary file copying and block I/O |
| 0.6.2 | Range loops, explicit numeric conversions and a text-mode command example |
| 0.7.0 | Direct ELF object generation |
| 0.7.1 | Freestanding object generation |
| 0.8.0 | Freestanding and bare-metal targets |
| 0.9.0 | Experimental Tarnix OS kernel module support |
| 1.0.0 | First stable release |

## Text-mode operating system goal

The target is a bootable system with a text console and interactive commands during 2027. First, build and validate command behavior as ordinary Z programs. Later milestones cover a freestanding target, an emulator-verified boot and console, and command execution on the booted system. This is a development goal with no fixed release date.

Longer-term goals include ARM64, RISC-V and self-hosting.
