# Z roadmap

The first stable compiler release is Z 1.0.0. Future milestones remain tentative.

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
| 0.9.0 | Experimental linked-in Tarnix OS kernel modules |
| 1.0.0 | Stable language and Linux x86-64 toolchain |

## Text-mode operating system goal

The target is a bootable system with a text console and interactive commands during 2027. The 0.8.0 example boots a Z shell in QEMU and runs built-in commands over serial. Future milestones include additional devices and commands, persistent storage, and expansion beyond linked-in Tarnix OS modules. This is a development goal with no fixed release date.

Longer-term goals include ARM64, RISC-V and self-hosting.
