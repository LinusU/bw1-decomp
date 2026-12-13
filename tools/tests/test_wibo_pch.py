"""Exercise the macOS PCH launcher without requiring wibo or the game compiler."""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


RUNNER = Path(__file__).resolve().parents[1] / "wibo-pch.py"


class WiboPchTests(unittest.TestCase):
    def test_compiler_can_rewrite_its_copy_even_on_failure(self):
        compiler = """
from pathlib import Path
import sys

pch = Path(sys.argv[1][3:])
assert pch.name == "BlackPCH.pch"
assert pch.read_bytes() == b"shared"
pch.write_bytes(b"rewritten")
sys.exit(int(sys.argv[2]))
"""
        with tempfile.TemporaryDirectory(prefix="pch test ") as directory:
            shared = Path(directory) / "BlackPCH.pch"
            shared.write_bytes(b"shared")
            for status in (0, 49):
                with self.subTest(status=status):
                    result = subprocess.run(
                        [sys.executable, RUNNER, sys.executable, "-c", compiler, "/Fp" + str(shared), str(status)]
                    )
                    self.assertEqual(result.returncode, status)
                    self.assertEqual(shared.read_bytes(), b"shared")
                    self.assertEqual(list(shared.parent.iterdir()), [shared])
