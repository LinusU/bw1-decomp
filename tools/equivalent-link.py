#!/usr/bin/env python3
"""Prepare an Equivalent unit for a --non-matching link that keeps the original image layout.

An Equivalent unit is functionally equivalent to the original but not byte-identical, so its
sections differ in size from the split's. Linked in the split's place, it would move everything
after it, and the image holds data no relocation describes (the import descriptors' RVAs, any
pointer the split missed), which then points at the wrong bytes. Instead both objects are linked:

- The split object keeps its place and its bytes, so nothing after it moves.
- The compiled object's sections are renamed (.text to eqtext, .rdata to eqrdata, .data to
  eqdata, .bss to eqbss), which the linker places in sections of their own after the image's.
- What both define, by name (file statics included), is paired without removing any bytes: the
  object that gives way keeps its definition under another name, and its relocations against it
  move to an undefined symbol for the other side's copy.
  - A function runs from the compiled object: the split's callers, vftables and initializer
    slots reach the compiled code, and the split's copy is left unreached.
  - The compiled object's other COMDATs (inline functions, strings, constants) get private
    names where the image has them: other objects define them too, not always as COMDATs.
  - Data stays the split's copy at its original address, which the compiled code uses.
- The compiled unit's dynamic initializers run from the split's .CRT$XCU slots, which reach them
  as functions like any other, and the compiled object's own .CRT$XCU is dropped (adding slots
  would grow .data). A nonempty compiled initializer with no slot in the split stops the build.

Usage: equivalent-link.py SPLIT.o COMPILED.o OUT_SPLIT.o OUT_COMPILED.o --symbols SYMBOLS.txt
"""

import argparse
import os
import re
import struct
import sys
from typing import Dict, List, Optional, Set, Tuple

IMAGE_SCN_CNT_CODE = 0x20
IMAGE_SCN_LNK_REMOVE = 0x800
IMAGE_SCN_LNK_COMDAT = 0x1000
IMAGE_SCN_LNK_NRELOC_OVFL = 0x01000000
IMAGE_SYM_CLASS_EXTERNAL = 2
IMAGE_SYM_CLASS_STATIC = 3
IMAGE_SYM_CLASS_WEAK_EXTERNAL = 105
SYMBOL_SIZE = 18
RELOCATION_SIZE = 10
SECTION_HEADER_SIZE = 40
FILE_HEADER_SIZE = 20
SHORT_NAME_SIZE = 8
RENAMED_SUFFIX = "$eq"
INITIALIZER_PREFIX = "_$E"
INITIALIZER_SECTION = ".CRT$XCU"
SECTION_RENAMES = {".text": "eqtext", ".rdata": "eqrdata", ".xdata": "eqrdata", ".data": "eqdata", ".bss": "eqbss"}


class Section:
    def __init__(self, index: int, offset: int, name: str, characteristics: int) -> None:
        self.index = index
        self.offset = offset
        self.name = name
        self.characteristics = characteristics


class Symbol:
    def __init__(self, index: int, offset: int, name: str, section: int, storage_class: int) -> None:
        self.index = index
        self.offset = offset
        self.name = name
        self.section = section
        self.storage_class = storage_class


class CoffObject:
    def __init__(self, path: str) -> None:
        self.path = path
        with open(path, "rb") as f:
            self.data = bytearray(f.read())
        (_, section_count, _, self.symbol_table, self.symbol_count, optional_size, _) = struct.unpack_from(
            "<HHIIIHH", self.data, 0
        )
        self.string_table = self.symbol_table + SYMBOL_SIZE * self.symbol_count
        (string_table_size,) = struct.unpack_from("<I", self.data, self.string_table)
        if self.string_table + string_table_size != len(self.data):
            sys.exit(f"{path}: the string table does not end the file")
        self.sections: List[Section] = []
        for i in range(section_count):
            offset = FILE_HEADER_SIZE + optional_size + SECTION_HEADER_SIZE * i
            (characteristics,) = struct.unpack_from("<I", self.data, offset + 36)
            self.sections.append(Section(i + 1, offset, self._read_name(offset), characteristics))
        self.symbols: List[Symbol] = []
        i = 0
        while i < self.symbol_count:
            offset = self.symbol_table + SYMBOL_SIZE * i
            section, _, storage_class, aux_count = struct.unpack_from("<hHBB", self.data, offset + 12)
            self.symbols.append(Symbol(i, offset, self._read_name(offset), section, storage_class))
            i += 1 + aux_count

    def _read_name(self, offset: int) -> str:
        raw = bytes(self.data[offset : offset + SHORT_NAME_SIZE])
        if raw[:4] == b"\0\0\0\0":
            (string_offset,) = struct.unpack_from("<I", raw, 4)
            start = self.string_table + string_offset
        elif raw[:1] == b"/" and raw[1:].rstrip(b"\0").isdigit():
            start = self.string_table + int(raw[1:].rstrip(b"\0"))
        else:
            return raw.rstrip(b"\0").decode("latin-1")
        return bytes(self.data[start : self.data.index(b"\0", start)]).decode("latin-1")

    def section_of(self, symbol: Symbol) -> Optional[Section]:
        if symbol.section <= 0:
            return None
        return self.sections[symbol.section - 1]

    def rename_symbol(self, symbol: Symbol, name: str) -> None:
        encoded = name.encode("latin-1")
        if len(encoded) <= SHORT_NAME_SIZE:
            self.data[symbol.offset : symbol.offset + SHORT_NAME_SIZE] = encoded.ljust(SHORT_NAME_SIZE, b"\0")
        else:
            (string_table_size,) = struct.unpack_from("<I", self.data, self.string_table)
            self.data.extend(encoded + b"\0")
            struct.pack_into("<I", self.data, self.string_table, string_table_size + len(encoded) + 1)
            struct.pack_into("<II", self.data, symbol.offset, 0, string_table_size)
        symbol.name = name

    def make_undefined(self, symbol: Symbol) -> None:
        # Value 0, section 0, external: a reference the linker resolves by name.
        struct.pack_into("<IhHB", self.data, symbol.offset + 8, 0, 0, 0, IMAGE_SYM_CLASS_EXTERNAL)
        symbol.section = 0
        symbol.storage_class = IMAGE_SYM_CLASS_EXTERNAL

    def add_undefined(self, name: str) -> int:
        """Append an external undefined symbol, return its index."""
        index = self.symbol_count
        record = bytearray(SYMBOL_SIZE)
        struct.pack_into("<IhHBB", record, 8, 0, 0, 0, IMAGE_SYM_CLASS_EXTERNAL, 0)
        self.data[self.string_table : self.string_table] = record
        self.string_table += SYMBOL_SIZE
        self.symbol_count += 1
        struct.pack_into("<I", self.data, 12, self.symbol_count)
        symbol = Symbol(index, self.symbol_table + SYMBOL_SIZE * index, "", 0, IMAGE_SYM_CLASS_EXTERNAL)
        self.symbols.append(symbol)
        self.rename_symbol(symbol, name)
        return index

    def redirect(self, symbol: Symbol, name: str) -> None:
        """Point every relocation against the symbol, and every weak alias of it (a class's ??_E of its
        ??_G), at an undefined symbol of that name."""
        index = self.add_undefined(name)
        for alias in self.symbols:
            if alias.storage_class == IMAGE_SYM_CLASS_WEAK_EXTERNAL:
                aux = alias.offset + SYMBOL_SIZE
                (target,) = struct.unpack_from("<I", self.data, aux)
                if target == symbol.index:
                    struct.pack_into("<I", self.data, aux, index)
        for section in self.sections:
            (pointer,) = struct.unpack_from("<I", self.data, section.offset + 24)
            (count,) = struct.unpack_from("<H", self.data, section.offset + 32)
            if section.characteristics & IMAGE_SCN_LNK_NRELOC_OVFL:
                (count,) = struct.unpack_from("<I", self.data, pointer)
            for i in range(count):
                entry = pointer + RELOCATION_SIZE * i
                (target,) = struct.unpack_from("<I", self.data, entry + 4)
                if target == symbol.index:
                    struct.pack_into("<I", self.data, entry + 4, index)

    def make_external(self, symbol: Symbol) -> None:
        self.data[symbol.offset + 16] = IMAGE_SYM_CLASS_EXTERNAL
        symbol.storage_class = IMAGE_SYM_CLASS_EXTERNAL

    def rename_section(self, section: Section, name: str) -> None:
        encoded = name.encode("latin-1")
        assert len(encoded) <= SHORT_NAME_SIZE
        self.data[section.offset : section.offset + SHORT_NAME_SIZE] = encoded.ljust(SHORT_NAME_SIZE, b"\0")
        section.name = name

    def set_characteristics(self, section: Section, characteristics: int) -> None:
        struct.pack_into("<I", self.data, section.offset + 36, characteristics)
        section.characteristics = characteristics

    def write(self, path: str) -> None:
        with open(path, "wb") as f:
            f.write(self.data)


TEMPLATE_STATIC_DATA = re.compile(r"^\?[A-Za-z_0-9]+@\?\$[^@]+@.*@@2")


def defined_symbols(obj: CoffObject, storage_class: int) -> Dict[str, Symbol]:
    """Defined symbols of a storage class by name, leaving out names the object defines twice."""
    found: Dict[str, Symbol] = {}
    repeated = set()
    for s in obj.symbols:
        if s.section <= 0 or s.storage_class != storage_class or obj.section_of(s) is None:
            continue
        if s.name.startswith(".") or s.name == obj.section_of(s).name:
            continue
        if s.name in found:
            repeated.add(s.name)
        found[s.name] = s
    for name in repeated:
        del found[name]
    return found


def is_code(obj: CoffObject, symbol: Symbol) -> bool:
    section = obj.section_of(symbol)
    return section is not None and bool(section.characteristics & IMAGE_SCN_CNT_CODE)


def is_comdat(obj: CoffObject, symbol: Symbol) -> bool:
    section = obj.section_of(symbol)
    return section is not None and bool(section.characteristics & IMAGE_SCN_LNK_COMDAT)


def is_shared_variable(obj: CoffObject, symbol: Symbol, image_comdats: Set[str]) -> bool:
    """A mangled variable (not a vftable, string or constant) the image defines as a COMDAT."""
    return (
        symbol.name in image_comdats
        and symbol.name.startswith("?")
        and not symbol.name.startswith("??")
        and not is_code(obj, symbol)
    )


def empty_initializer(coff, index: int) -> bool:
    """Recognize the MSVC stub that jumps directly to an empty local function."""
    stub = coff.symbols[index]
    if stub.storage != IMAGE_SYM_CLASS_STATIC or stub.section <= 0:
        return False
    section = coff.section(stub.section)
    if stub.value + 5 > section.size or coff.bytes(stub.section, stub.value, 5) != b"\xe9\0\0\0\0":
        return False
    relocs = [r for r in section.relocations if stub.value <= r.offset < stub.value + 5]
    if len(relocs) != 1 or relocs[0].offset != stub.value + 1 or relocs[0].name != "IMAGE_REL_I386_REL32":
        return False
    body = coff.symbols[relocs[0].symbol_index]
    return (
        body.storage == IMAGE_SYM_CLASS_STATIC
        and body.section > 0
        and body.name.startswith(INITIALIZER_PREFIX)
        and body.type & 0x20
        and body.value < coff.section(body.section).size
        and coff.bytes(body.section, body.value, 1) == b"\xc3"
    )


def unpaired_initializers(compiled: CoffObject, paired: Set[int]) -> List[str]:
    # MSVC also gives _$E names to helpers and local static destructors. Those
    # are called by other compiled code and need no startup slot of their own.
    candidates = {
        s.index for s in compiled.symbols
        if s.name.startswith(INITIALIZER_PREFIX) and is_code(compiled, s) and s.index not in paired
    }
    if not candidates:
        return []
    from decomp_binary import Coff

    coff = Coff.read(compiled.path)
    roots = {r.symbol_index for sec in coff.sections if sec.name == INITIALIZER_SECTION for r in sec.relocations}
    return sorted(coff.symbols[i].name for i in candidates & roots if not empty_initializer(coff, i))


def prepare(split: CoffObject, compiled: CoffObject, tag: str, image_symbols: Set[str], image_comdats: Set[str]) -> List[str]:
    """Pair what both objects define, return the compiled initializers no split slot runs."""
    local = f"{RENAMED_SUFFIX}${tag}"
    pairs: List[Tuple[Symbol, Symbol]] = []
    for storage_class in (IMAGE_SYM_CLASS_EXTERNAL, IMAGE_SYM_CLASS_STATIC):
        split_defs = defined_symbols(split, storage_class)
        compiled_defs = defined_symbols(compiled, storage_class)
        pairs.extend((split_defs[n], compiled_defs[n]) for n in sorted(set(split_defs) & set(compiled_defs)))

    for in_split, in_compiled in pairs:
        name = in_split.name
        if is_code(compiled, in_compiled):
            if name in image_comdats:
                # A shared COMDAT (an inline function other units also define): the original
                # stays, and the compiled object keeps a private copy (below).
                continue
            # The compiled function replaces the original, whose bytes stay unreached.
            target = name
            if in_compiled.storage_class != IMAGE_SYM_CLASS_EXTERNAL:
                target = name + local
                compiled.rename_symbol(in_compiled, target)
                compiled.make_external(in_compiled)
            if in_split.storage_class == IMAGE_SYM_CLASS_EXTERNAL:
                split.rename_symbol(in_split, name + "$orig" + local)
            split.redirect(in_split, target)
        else:
            # Data keeps the original's copy at its original address.
            target = name
            if in_split.storage_class != IMAGE_SYM_CLASS_EXTERNAL:
                target = name + local
                split.rename_symbol(in_split, target)
                split.make_external(in_split)
            if in_compiled.storage_class == IMAGE_SYM_CLASS_EXTERNAL:
                compiled.rename_symbol(in_compiled, name + "$unused" + local)
            compiled.redirect(in_compiled, target)

    # The image names its import slots with the characters of a mangled name replaced
    # (__imp_?F@C@@XZ is __imp__F_C__XZ@4), so the compiled code's imports are renamed to those.
    for symbol in compiled.symbols:
        if (
            symbol.storage_class == IMAGE_SYM_CLASS_EXTERNAL
            and symbol.section == 0
            and symbol.name.startswith("__imp_")
            and symbol.name not in image_symbols
        ):
            slot = re.sub(r"[?@$]", "_", symbol.name) + "@4"
            if slot in image_symbols:
                compiled.rename_symbol(symbol, slot)

    # A template's static data member (LHScriptX<T>::Pram) the original keeps in unsplit .bss:
    # no split object defines it, so the compiled code uses the image's copy.
    split_externals = defined_symbols(split, IMAGE_SYM_CLASS_EXTERNAL)
    for symbol in compiled.symbols:
        if (
            symbol.storage_class == IMAGE_SYM_CLASS_EXTERNAL
            and symbol.section > 0
            and compiled.section_of(symbol) is not None
            and not is_code(compiled, symbol)
            and not is_comdat(compiled, symbol)
            and TEMPLATE_STATIC_DATA.match(symbol.name)
            and symbol.name in image_symbols
            and symbol.name not in split_externals
        ):
            name = symbol.name
            print(f"{tag}: using the image's {name}", file=sys.stderr)
            compiled.rename_symbol(symbol, name + "$unused" + local)
            compiled.redirect(symbol, name)

    paired = {in_compiled.index for in_split, in_compiled in pairs if in_split.name not in image_comdats}
    # The image's other objects define the compiled unit's other COMDATs (inline functions,
    # strings, constants) too, some not as COMDATs: the compiled object keeps private copies.
    for symbol in compiled.symbols:
        if (
            symbol.storage_class == IMAGE_SYM_CLASS_EXTERNAL
            and symbol.section > 0
            and is_comdat(compiled, symbol)
            and symbol.name in image_symbols
            and symbol.index not in paired
        ):
            if is_shared_variable(compiled, symbol, image_comdats):
                # A template's static data member (std::_Tree's _Nil): the original code
                # initializes the image's copy, so the compiled code must use that one.
                compiled.redirect(symbol, symbol.name)
            compiled.rename_symbol(symbol, symbol.name + local)

    lost = unpaired_initializers(compiled, paired)

    for section in compiled.sections:
        if section.name == INITIALIZER_SECTION:
            compiled.set_characteristics(section, section.characteristics | IMAGE_SCN_LNK_REMOVE)
            continue
        base = section.name.split("$")[0]
        if base in SECTION_RENAMES:
            compiled.rename_section(section, SECTION_RENAMES[base])
    return lost


def relabel_against_whole_split(split_path: str, compiled_path: str) -> Optional[str]:
    """A copy of the compiled object whose initializer labels are named after the split's, pairing
    against all of the split's slots (tools/label-objects.py pairs only the part of a multi-object
    split that defines our functions). None if nothing was renamed."""
    import importlib.util
    import tempfile

    tools = os.path.dirname(os.path.abspath(__file__))
    spec = importlib.util.spec_from_file_location("label_objects", os.path.join(tools, "label-objects.py"))
    label_objects = importlib.util.module_from_spec(spec)
    sys.path.insert(0, tools)
    spec.loader.exec_module(label_objects)
    label_objects.relabel.own_part = lambda target, compiled: target.entries
    mapping = label_objects.renames(split_path, compiled_path)
    if not mapping:
        return None
    with open(compiled_path, "rb") as f:
        data = f.read()
    data, _ = label_objects.rename_symbols(data, mapping)
    handle, path = tempfile.mkstemp(suffix=".o", dir=os.path.dirname(os.path.abspath(compiled_path)))
    with os.fdopen(handle, "wb") as f:
        f.write(data)
    return path


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("split")
    parser.add_argument("compiled")
    parser.add_argument("out_split")
    parser.add_argument("out_compiled")
    parser.add_argument("--symbols", required=True, help="the module's symbols.txt")
    args = parser.parse_args()
    tag = re.sub(r"[^A-Za-z0-9]", "_", os.path.splitext(os.path.normpath(args.compiled))[0])
    image_symbols = set()
    image_comdats = set()
    with open(args.symbols) as f:
        for line in f:
            name, _, rest = line.partition(" = ")
            if rest:
                image_symbols.add(name)
                if " comdat" in rest:
                    image_comdats.add(name)
    compiled_path = args.compiled
    split = CoffObject(args.split)
    compiled = CoffObject(compiled_path)
    lost = prepare(split, compiled, tag, image_symbols, image_comdats)
    if lost:
        # The split holds more than one original object (more ctype guards than ours), so the
        # build's labelling paired none of our initializers with its slots: pair them against
        # every slot of the split instead and try again.
        relabelled = relabel_against_whole_split(args.split, args.compiled)
        if relabelled is not None:
            compiled_path = relabelled
            split = CoffObject(args.split)
            compiled = CoffObject(compiled_path)
            lost = prepare(split, compiled, tag, image_symbols, image_comdats)
            os.unlink(relabelled)
    if lost:
        sys.exit(f"{args.compiled}: initializers with no slot in the split: {', '.join(lost)}")
    split.write(args.out_split)
    compiled.write(args.out_compiled)


if __name__ == "__main__":
    main()
