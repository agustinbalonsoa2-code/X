# Bare-metal text console

<img src="../assets/z-logo.png" alt="Official Z Programming Language logo" width="96">

The example boots a Z kernel in an x86-64 PC emulator and accepts commands through the serial terminal. The host runs QEMU. The guest code runs independently of a host operating system API.

## Build, boot and test

Install the host build tools listed in the README and make QEMU available on PATH. The automated console test also uses Python 3.

```sh
make boot-image
make boot-run
make boot-test
```

`make boot-image` produces `build/z-console.img`. The interactive runner and the test use temporary copies of the image. Set `QEMU=/path/to/qemu-system-x86_64` on the make command line to select an emulator.

| Command | Effect |
| --- | --- |
| `help` | Lists the commands |
| `version` | Shows the release and target |
| `echo TEXT` | Repeats text |
| `clear` | Clears an ANSI-compatible terminal |
| `halt` | Stops the guest and exits QEMU when its debug-exit device is attached |

The prompt accepts CR, LF and CRLF line endings, printable ASCII and backspace. It discards lines longer than 128 bytes and returns to the prompt.

## Startup

The BIOS boot sector reads the flat kernel from the disk image, sets up an identity mapping for the first 2 MiB and switches to long mode. The startup stub clears static zero-initialized storage, configures COM1 and calls the freestanding Z kernel. The kernel uses the native ELF backend and links with the boot platform's assembly symbols.

This image is tested on QEMU's BIOS PC model. It uses polling for serial I/O and has built-in commands. It has no filesystem, process scheduling, graphics, UEFI support or exception handlers. Physical machines have yet to be tested. The [Tarnix module example](tarnix-modules.md) is a separate integration with the Tarnix kernel.
