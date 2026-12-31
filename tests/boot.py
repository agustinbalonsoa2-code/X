"""Boot the example in QEMU, drive its serial console, and check its exit."""
import os
import select
import shutil
import subprocess
import sys
import tempfile
import time


def exercise(emulator, image):
    with tempfile.TemporaryDirectory() as directory:
        disk = os.path.join(directory, "console.img")
        shutil.copyfile(image, disk)
        run_image(emulator, disk)


def run_image(emulator, image):
    args = [
        emulator, "-machine", "pc", "-m", "32M", "-display", "none",
        "-monitor", "none", "-serial", "stdio", "-nic", "none", "-no-reboot",
        "-drive", f"file={image},format=raw,if=ide",
        "-device", "isa-debug-exit,iobase=0xf4,iosize=4",
    ]
    with tempfile.TemporaryFile() as stderr, subprocess.Popen(
        args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=stderr,
        bufsize=0,
    ) as vm:
        pending = b""
        transcript = bytearray()

        def read_until(marker):
            nonlocal pending
            deadline = time.monotonic() + 12
            while marker not in pending:
                remaining = deadline - time.monotonic()
                if remaining <= 0 or not select.select([vm.stdout], [], [], remaining)[0]:
                    raise AssertionError(f"Timed out waiting for {marker!r}")
                chunk = os.read(vm.stdout.fileno(), 4096)
                if not chunk:
                    raise AssertionError(f"VM exited before sending {marker!r}")
                transcript.extend(chunk)
                pending += chunk
            end = pending.index(marker) + len(marker)
            result, pending = pending[:end], pending[end:]
            return result

        def issue(line, expected):
            vm.stdin.write(line)
            response = read_until(b"z> ")
            if expected not in response:
                raise AssertionError(f"Expected {expected!r} in {response!r}")

        try:
            startup = read_until(b"z> ")
            assert b"Z boot console\r\n" in startup, startup
            issue(b"help\r", b"help  version  echo TEXT  clear  halt\r\n")
            issue(b"version\r\n", b"Z 1.0.0 (x86_64-none)\r\n")
            issue(b"echo hello Z\n", b"\r\nhello Z\r\n")
            issue(b"echo aX\x7fb\r", b"\r\nab\r\n")
            issue(b"clear\r", b"\x1b[2J\x1b[H")
            issue(b"missing\r", b"Unknown command\r\n")
            issue(b"echo " + b"x" * 123 + b"\r", b"\r\n" + b"x" * 123 + b"\r\n")
            issue(b"x" * 129 + b"\r", b"Line too long\r\n")
            issue(b"echo recovered\r", b"\r\nrecovered\r\n")
            vm.stdin.write(b"halt\r")
            read_until(b"System halted\r\n")
            status = vm.wait(timeout=6)
            assert status == 33, f"Expected QEMU debug exit 33, got {status}"
        except Exception:
            print(f"Serial transcript: {bytes(transcript)!r}", file=sys.stderr)
            stderr.seek(0)
            print(stderr.read().decode(errors="replace"), file=sys.stderr)
            raise
        finally:
            if vm.poll() is None:
                vm.kill()
    print("QEMU boot, serial commands, line editing, recovery and halt passed")


if __name__ == "__main__":
    exercise(*sys.argv[1:])
