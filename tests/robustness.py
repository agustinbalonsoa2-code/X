"""Exercise the frontend with deterministic source mutations."""
import os
from pathlib import Path
import random
import subprocess
import sys
import tempfile


def main():
    compiler = Path(sys.argv[1]).resolve()
    fixtures = tuple(Path(path).read_bytes() for path in ("examples/count.z", "examples/hex.z"))
    generator = random.Random(100)
    edits = b"{}();:[]=*!&|,+-./0123456789ab\xff\x00\n"
    total = 400
    with tempfile.TemporaryDirectory(dir="build") as directory:
        path = Path(directory, "mutated.z")
        for case in range(total):
            data = generator.choice(fixtures)
            for _ in range(generator.randrange(1, 6)):
                first = generator.randrange(len(data) + 1)
                last = first + generator.randrange(0, 8)
                inserted = bytes(generator.choices(edits, k=generator.randrange(0, 12)))
                data = data[:first] + inserted + data[last:]
            path.write_bytes(data)
            result = subprocess.run([compiler, "check", path], timeout=3,
                                    capture_output=True, env={**os.environ, "LC_ALL": "C"})
            if result.returncode == 0 and not result.stderr:
                continue
            if result.returncode != 1 or not result.stderr.startswith(b"error[Z"):
                raise RuntimeError(f"Unexpected result in case {case}: {result.returncode}, "
                                   f"{result.stderr[:600]!r}")
    print(f"{total} source mutations checked without crashes or hangs")


if __name__ == "__main__":
    main()
