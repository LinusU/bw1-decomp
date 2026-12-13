"""Run an MSVC 6 /Yu compile under macOS wibo without modifying the shared PCH."""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def main(args):
    # The default mapped PCH load faults under wibo on Apple Silicon. /d1BMOVE
    # avoids the fault but cl rewrites the PCH, even on a successful /Yu compile.
    index = next(i for i, arg in enumerate(args) if arg.startswith("/Fp"))
    source = Path(args[index][3:])
    with tempfile.TemporaryDirectory(dir=source.parent) as directory:
        private = Path(directory) / source.name
        shutil.copyfile(source, private)
        args[index] = "/Fp" + str(private)
        return subprocess.call(args)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
