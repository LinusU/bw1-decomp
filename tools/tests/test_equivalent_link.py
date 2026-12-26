"""Small MSVC-style objects for the optional source link's startup checks."""

import importlib.util
from pathlib import Path
import struct
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
spec = importlib.util.spec_from_file_location("equivalent_link", TOOLS / "equivalent-link.py")
link = importlib.util.module_from_spec(spec)
spec.loader.exec_module(link)


def initializer_object(body, addend=0, storage=3, relocation=20):
    """One startup slot, a jump stub, its body and a separate local destructor."""
    code = b"\xe9" + struct.pack("<i", addend) + body + b"\xc3"
    raw = 20 + 2 * 40
    slot = raw + len(code)
    relocs = slot + 4
    header = struct.pack("<HHIIIHH", 0x14C, 2, 0, relocs + 20, 3, 0, 0)
    text = struct.pack("<8sIIIIIIHHI", b".text", 0, 0, len(code), raw, relocs, 0, 1, 0, 0x20)
    crt = struct.pack("<8sIIIIIIHHI", b".CRT$XCU", 0, 0, 4, slot, relocs + 10, 0, 1, 0, 0x40)
    refs = struct.pack("<IIHIIH", 1, 1, relocation, 0, 0, 6)
    symbols = b"".join(
        struct.pack("<8sIhHBB", name, offset, 1, 0x20, scope, 0)
        for name, offset, scope in ((b"_$E1", 0, 3), (b"_$E2", 5, storage), (b"_$E3", 5 + len(body), 3))
    )
    return header + text + crt + code + bytes(4) + refs + symbols + struct.pack("<I", 4)


class InitializerTests(unittest.TestCase):
    def missing(self, body, paired=(), **kwargs):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "compiled.o"
            path.write_bytes(initializer_object(body, **kwargs))
            return link.unpaired_initializers(link.CoffObject(path), set(paired))

    def test_only_the_slot_target_needs_a_pair(self):
        self.assertEqual(self.missing(b"\x40\xc3"), ["_$E1"])
        self.assertEqual(self.missing(b"\x40\xc3", paired=[0]), [])

    def test_jump_to_local_return_is_empty(self):
        self.assertEqual(self.missing(b"\xc3"), [])

    def test_unproven_targets_still_fail(self):
        for kwargs in ({"addend": 1}, {"storage": 2}, {"relocation": 6}):
            with self.subTest(**kwargs):
                self.assertEqual(self.missing(b"\xc3", **kwargs), ["_$E1"])


if __name__ == "__main__":
    unittest.main()
