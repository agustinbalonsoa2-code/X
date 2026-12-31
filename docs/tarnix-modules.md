# Tarnix kernel modules

X supports trusted, linked-in modules for Tarnix OS kernel module ABI 1. The target produces a freestanding x86-64 ELF object with a descriptor that the kernel can pass to `kernel_module_start`.

## Build a module

A module supplies an initializer with the signature `func module_init(): bool`. Return true to register successfully. The example calls the kernel's `console_put` function to announce initialization.

```sh
make
./xc check examples/tarnix-module/hello.x --target=x86_64-tarnix
./xc object examples/tarnix-module/hello.x --target=x86_64-tarnix \
    --module-name xhello -o build/xhello.o
readelf -sWr build/xhello.o
```

The module name must be an ASCII identifier of at most 63 bytes. Each module gets its own internal function namespace, so different modules can define the same helper names. Linux runtime functions are unavailable. Supply any additional `extern func` symbols when linking the kernel.

## Register in the kernel

Add the object to the kernel link and pass its descriptor to the Tarnix registry during startup.

```c
#include "kernel_module.h"

extern const struct kernel_module x_module_xhello;

/* Call during kernel startup and handle failure. */
bool start_xhello(void) {
    return kernel_module_start(&x_module_xhello);
}
```

The descriptor is 24 bytes on the verified x86-64 ABI. Its ABI number is a 32-bit value at offset 0. The name and initializer are pointers at offsets 8 and 16. ELF relocations set both pointers at link time. A module that initializes successfully appears in `lsmod`.

## QEMU verification

```sh
make tarnix-test X_TARNIX_SRC=/path/to/tarnix-os
```

The test expects the Tarnix OS 0.6.179 build layout, GNU C and C++ compilers, binutils, Python 3 and QEMU. It copies the required Tarnix source into a temporary directory, registers the example in that copy, builds a BIOS USB image and boots it. It checks the initializer's serial message and the `xhello` entry in `lsmod`. Set `QEMU=/path/to/qemu-system-x86_64` if needed. The supplied source tree stays untouched.

The tested target is ABI 1 on Tarnix OS 0.6.179. Modules are part of the kernel at link time and run with kernel privileges. Dynamic loading, unloading and compatibility with other Tarnix versions remain outside this release.
