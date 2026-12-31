"""Link an X module into a temporary Tarnix checkout and boot its BIOS image."""
import argparse
import json
from pathlib import Path
import re
import shutil
import select
import subprocess
import tempfile
import time


def replace_once(path, left, right):
    text = path.read_text()
    if text.count(left) != 1:
        raise RuntimeError(f"Unsupported Tarnix source layout in {path.name}")
    path.write_text(text.replace(left, right, 1))


def build_copy(source, work, module, log_path):
    for directory in ("assets", "boot", "include", "kernel", "rootfs", "tools", "user", "vendor"):
        shutil.copytree(source / directory, work / directory)
    shutil.copyfile(source / "Makefile", work / "Makefile")
    build = work / "build"
    build.mkdir()
    shutil.copyfile(module, build / "xhello.o")

    main = work / "kernel/core/main.c"
    replace_once(main, '#include "kernel_module.h"',
                 '#include "kernel_module.h"\n'
                 '#include <stddef.h>\n'
                 '_Static_assert(KERNEL_MODULE_ABI == 1U, "X module ABI version");\n'
                 '_Static_assert(sizeof(struct kernel_module) == 24, "X module ABI size");\n'
                 '_Static_assert(offsetof(struct kernel_module, abi) == 0 &&\n'
                 '               offsetof(struct kernel_module, name) == 8 &&\n'
                 '               offsetof(struct kernel_module, initialize) == 16,\n'
                 '               "X module ABI field layout");\n'
                 'extern const struct kernel_module x_module_xhello;')
    replace_once(main, '    if (!tasks_init())',
                 '    if (!kernel_module_start(&x_module_xhello))\n'
                 '        panic("Register the X kernel module");\n'
                 '    if (!tasks_init())')
    makefile = work / "Makefile"
    replace_once(makefile, '$(BUILD)/kernel.elf: $(OBJECTS)',
                 'OBJECTS += $(BUILD)/xhello.o\n\n$(BUILD)/kernel.elf: $(OBJECTS)')
    targets = re.findall(r"^VERSION\s*:?=\s*(\S+)\s*$", makefile.read_text(), re.M)
    if len(targets) != 1:
        raise RuntimeError("Could not identify the Tarnix version")
    image = Path(f"build/tarnix-os-{targets[0]}-bios-usb.img")
    with log_path.open("w") as log:
        result = subprocess.run(["make", "-j4", str(image)], cwd=work,
                                stdout=log, stderr=subprocess.STDOUT)
    if result.returncode:
        tail = "\n".join(log_path.read_text(errors="replace").splitlines()[-25:])
        raise RuntimeError(f"Tarnix build failed. Log at {log_path}\n{tail}")
    return work / image


def wait_for(vm, predicate, description, timeout=20):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        result = predicate()
        if result:
            return result
        if vm.poll() is not None:
            raise RuntimeError(f"QEMU exited before {description}: {vm.returncode}")
        time.sleep(0.04)
    raise RuntimeError(f"Timed out waiting for {description}")


def qmp_read(vm, deadline):
    remaining = deadline - time.monotonic()
    if remaining <= 0 or not select.select([vm.stdout], [], [], remaining)[0]:
        raise RuntimeError("Timed out waiting for QMP")
    line = vm.stdout.readline()
    if not line:
        raise RuntimeError("QEMU closed the QMP connection")
    return json.loads(line)


def command(vm, name, arguments=None):
    request = {"execute": name}
    if arguments is not None:
        request["arguments"] = arguments
    vm.stdin.write(json.dumps(request).encode() + b"\r\n")
    deadline = time.monotonic() + 4
    while True:
        message = qmp_read(vm, deadline)
        if "error" in message:
            raise RuntimeError(str(message["error"]))
        if "return" in message:
            return message["return"]


def read_text(path):
    return path.read_text(errors="replace") if path.exists() else ""


def boot(emulator, image, root):
    serial = root / "serial.log"
    errors = root / "qemu.log"
    prompt = re.compile(r"(?:^|\n)[^\n]*\$ $")
    ansi = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")
    args = [
        emulator, "-machine", "pc,accel=tcg", "-m", "64M", "-display", "none",
        "-monitor", "none", "-nic", "none", "-no-reboot", "-boot", "strict=on",
        "-usb", "-drive", f"file={image},format=raw,if=none,id=tarnix",
        "-device", "usb-storage,drive=tarnix,bootindex=1",
        "-serial", f"file:{serial}", "-qmp", "stdio",
    ]
    with errors.open("w") as stderr, subprocess.Popen(
        args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=stderr, bufsize=0,
    ) as vm:
        try:
            def console():
                return ansi.sub("", read_text(serial))

            def startup():
                text = console()
                return text if prompt.search(text) else None

            text = wait_for(vm, startup, "the Tarnix shell")
            if "X kernel module initialized." not in text:
                raise AssertionError("Tarnix reached its shell without the X initializer marker")

            if "QMP" not in qmp_read(vm, time.monotonic() + 4):
                raise RuntimeError("Missing QEMU QMP greeting")
            command(vm, "qmp_capabilities")
            offset = len(text)
            for key in ("l", "s", "m", "o", "d", "ret"):
                command(vm, "send-key",
                        {"keys": [{"type": "qcode", "data": key}], "hold-time": 50})
                time.sleep(0.10)

            def response():
                output = console()[offset:]
                return output if prompt.search(output) else None

            output = wait_for(vm, response, "lsmod response")
            if "xhello" not in output.splitlines():
                raise AssertionError(f"X descriptor absent from lsmod: {output!r}")
            print("Tarnix BIOS boot, X initializer and lsmod registration passed")
        except Exception:
            print(read_text(serial)[-4000:])
            print(read_text(errors)[-1000:])
            raise
        finally:
            if vm.poll() is None:
                vm.kill()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--module", type=Path, required=True)
    parser.add_argument("--qemu", default="qemu-system-x86_64")
    parser.add_argument("--log", type=Path, required=True)
    options = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="x-tarnix-") as tmp:
        root = Path(tmp)
        work = root / "src"
        work.mkdir()
        image = build_copy(options.source.resolve(), work, options.module.resolve(), options.log.resolve())
        boot(options.qemu, image, root)
