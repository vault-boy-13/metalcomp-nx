"""Read-only evidence checks for the AArch64 GNU-link / elf2nro envelope in M0."""
from __future__ import annotations

import os
import re
import struct
from pathlib import Path


class Rejection(ValueError):
    def __init__(self, code: str, where: str, detail: str):
        super().__init__(detail)
        self.code, self.where, self.detail = code, where, detail


def need(ok: bool, code: str, where: str, detail: str) -> None:
    if not ok:
        raise Rejection(code, where, detail)


ELF = struct.Struct("<16sHHIQQQIHHHHHH")
PH = struct.Struct("<II6Q")
SH = struct.Struct("<II4QII2Q")
SYM = struct.Struct("<IBBHQQ")
ARCHIVES = {"libdeko3d.a", "libnx.a", "libc.a", "libm.a", "libsysbase.a",
            "libgcc.a", "libgcc_eh.a", "libstdc++.a", "libatomic.a", "libnosys.a"}
ANCHORS = {"_start", "main", "dkShaderInitialize", "dkQueueSubmitCommands"}


def elf_header(data: bytes, kind: int) -> tuple:
    need(len(data) >= ELF.size, "ELF_FORMAT", "artifact", "truncated ELF header")
    header = ELF.unpack_from(data)
    need(header[0][:7] == b"\x7fELF\x02\x01\x01" and header[1:4] == (kind, 183, 1)
         and header[8] == ELF.size, "ELF_ARCH", "artifact",
         "expected ELF64 little-endian AArch64 and the declared ELF type")
    return header


def extent(data: bytes, off: int, length: int) -> bytes:
    need(off <= len(data) and length <= len(data) - off, "ELF_FORMAT", "elf",
         "ELF table/segment outside file")
    return data[off:off + length]


def linked_elf(data: bytes) -> tuple[bytes, list[tuple], dict[str, int]]:
    h = elf_header(data, 3)  # ADR-01 Horizon PIE
    need(h[9] == PH.size and h[11] == SH.size and 0 < h[10] < 128 and h[12] > 0,
         "ELF_FORMAT", "elf", "program and section headers required")
    programs = list(PH.iter_unpack(extent(data, h[5], h[10] * PH.size)))
    sections = list(SH.iter_unpack(extent(data, h[6], h[12] * SH.size)))
    need(not any(p[0] == 3 for p in programs), "ELF_FORMAT", "elf", "PT_INTERP is not a native Horizon package")
    loads = [(p[2], p[3], p[5], p[6]) for p in programs if p[0] == 1]
    need(len(loads) == 3 and all(s[2] <= s[3] for s in loads),
         "ELF_FORMAT", "elf", "expected three load segments")
    ids, values = set(), {}
    for section in sections:
        if section[1] == 7:  # SHT_NOTE
            note = extent(data, section[4], section[5])
            pos = 0
            while pos + 12 <= len(note):
                ns, ds, kind = struct.unpack_from("<3I", note, pos)
                n = pos + 12
                d = n + ((ns + 3) & ~3)
                end = d + ((ds + 3) & ~3)
                need(end <= len(note), "ELF_FORMAT", "elf", "truncated ELF note")
                if kind == 3 and note[n:n + ns] == b"GNU\x00":
                    ids.add(note[d:d + ds])
                pos = end
        if section[1] == 2:  # SHT_SYMTAB, require unstripped side artifact
            need(section[9] == SYM.size and section[5] % SYM.size == 0
                 and section[6] < len(sections) and sections[section[6]][1] == 3,
                 "ELF_FORMAT", "elf", "invalid static symbol table")
            names = sections[section[6]]
            strings = extent(data, names[4], names[5])
            for name, _, _, shndx, value, _ in SYM.iter_unpack(extent(data, section[4], section[5])):
                end = strings.find(b"\0", name)
                need(end >= 0, "ELF_FORMAT", "elf", "invalid static symbol name")
                label = strings[name:end].decode("ascii", "replace")
                if label in ANCHORS and shndx != 0:
                    need(label not in values or values[label] == value, "ELF_FORMAT", "elf",
                         "contradictory link symbol")
                    values[label] = value
    need(len(ids) == 1 and len(next(iter(ids))) == 20 and ANCHORS == values.keys()
         and h[4] == values["_start"], "ELF_ID", "elf", "expected SHA1 build ID and deko3d/entry link anchors")
    return next(iter(ids)), loads, values


def linked_nro(elf: bytes, nro: bytes, build_id: bytes, loads: list[tuple]) -> None:
    need(len(nro) >= 0x80 and nro[0x10:0x14] == b"NRO0", "NRO_FORMAT", "nro", "missing NRO0 header")
    version, size, flags = struct.unpack_from("<3I", nro, 0x14)
    need(version == 0 and size <= len(nro) and flags in (0, 1), "NRO_FORMAT", "nro",
         "unsupported NRO header")
    need(nro[0x40:0x60] == build_id.ljust(32, b"\0"), "NRO_ELF_MISMATCH", "nro", "build ID differs from ELF")
    previous = 0
    for i, (off, vaddr, size_file, _) in enumerate(loads):
        start, span = struct.unpack_from("<2I", nro, 0x20 + i * 8)
        need(start == vaddr == previous and span == (size_file + 4095) & ~4095
             and span > 0 and start + span <= size, "NRO_FORMAT", "nro", "segment layout differs from ELF")
        seg = extent(elf, off, size_file)
        if i == 0:
            need(size_file >= 0x80 and seg[:0x10] == nro[:0x10], "NRO_ELF_MISMATCH", "nro",
                 "NRO start outside packaging header differs")
        skip = 0x80 if i == 0 else 0
        need(nro[start + skip:start + size_file] == seg[skip:]
             and not any(nro[start + size_file:start + span]), "NRO_ELF_MISMATCH", "nro",
             f"segment {i} bytes differ from ELF")
        previous += span
    _, _, data_size, data_mem = loads[-1]
    bss = max(0, data_mem - ((data_size + 4095) & ~4095))
    need(previous == size and struct.unpack_from("<I", nro, 0x38)[0] == ((bss + 4095) & ~4095),
         "NRO_FORMAT", "nro", "image or BSS size differs from ELF")
    if len(nro) != size:
        # ASET may append icon/NACP/RomFS; file hash pins bytes, these checks bound all spans.
        aset = nro[size:]
        need(len(aset) >= 56 and aset[:8] == b"ASET\0\0\0\0", "NRO_FORMAT", "nro", "unrecognized asset trailer")
        ranges = sorted((s, n) for s, n in struct.iter_unpack("<QQ", aset[8:56]) if s or n)
        end = 56
        for start, span in ranges:
            need(start >= end and span > 0 and start + span <= len(aset),
                 "NRO_FORMAT", "nro", "invalid asset extent")
            end = start + span
        need(end == len(aset), "NRO_FORMAT", "nro", "unaccounted asset bytes")


LOAD = re.compile(r"^LOAD[ \t]+(.+)$")
MEMBER = re.compile(r"^\s*([^()\s].*?\.a)\([^\r\n()]+\)(?:\s|$)")
OUTPUT = re.compile(r"^OUTPUT\((.+)[ \t]+elf64-littleaarch64\)\s*$")
SYMBOL = re.compile(r"^\s*(0x[0-9a-fA-F]+)\s+([A-Za-z0-9_]+)\s*$")


def verify_map(text: str, work: Path, elf: Path, inputs: set[Path], symbols: dict[str, int]) -> None:
    def resolve(value: str) -> Path:
        value = value.strip().strip('"')
        need(not value.replace("\\", "/").startswith("//"), "MAP_FORMAT", "map", "UNC/device link input")
        path = Path(value)
        need(not path.drive or path.is_absolute(), "MAP_FORMAT", "map", "drive-relative link input")
        # Map text is untrusted. Normalize lexically, without touching an unlisted file or
        # following its symlinks. The allowlisted physical files were already checked separately.
        return Path(os.path.abspath(work / path))

    loads, used, outputs, addresses = set(), set(), [], {}
    preamble = False
    for line in text.splitlines():
        if line.startswith("Archive member included to satisfy reference"):
            preamble = True
        elif line in ("As-needed library included to satisfy reference by file (symbol)",
                      "Merging program properties", "Discarded input sections",
                      "Memory Configuration", "Linker script and memory map"):
            preamble = False
        if match := LOAD.fullmatch(line):
            val = match[1].strip()
            if val != "linker stubs":
                loads.add(resolve(val))
        # GNU ld's archive selection preamble starts member rows at column zero.
        # Indented section contribution/caller rows also contain '(member)' but are not paths.
        if preamble and line and not line[0].isspace() and (match := MEMBER.match(line)):
            used.add(resolve(match[1]))
        if match := OUTPUT.fullmatch(line):
            outputs.append(resolve(match[1]))
        if (match := SYMBOL.fullmatch(line)) and match[2] in symbols:
            addresses.setdefault(match[2], set()).add(int(match[1], 16))
    need(outputs == [elf], "MAP_ELF_MISMATCH", "map", "GNU map OUTPUT does not name this AArch64 ELF")
    rogue = loads | used
    rogue = rogue - inputs
    need(not rogue, "MAP_UNDECLARED_INPUT", "map", f"unlisted load/member: {sorted(p.name for p in rogue)}")
    need(loads == inputs and {"libnx.a", "libdeko3d.a"} <= {p.name for p in used}
         and all(p.name in ARCHIVES for p in (loads | used) if p.suffix.lower() == ".a"),
         "MAP_GRAPH", "map", "actual LOAD inputs or admitted archive members differ")
    need(addresses == {s: {v} for s, v in symbols.items()}, "MAP_ELF_MISMATCH", "map",
         "GNU map anchor addresses differ from ELF symbols")


def dksh(data: bytes, stage: int) -> None:
    # v1 only accepts the audited single-program envelope. Full shader layout is BR-13.
    need(len(data) >= 48, "DKSH_FORMAT", "shaders", "truncated DKSH")
    magic, header, ctrl, code, offset, count = struct.unpack_from("<4s5I", data)
    need(magic == b"DKSH" and (header, offset, count) == (24, 24, 1) and ctrl >= 48
         and code > 0 and (ctrl | code) % 256 == 0 and ctrl + code == len(data),
         "DKSH_FORMAT", "shaders", "invalid single-program DKSH envelope")
    kind, entry = struct.unpack_from("<2I", data, offset)
    need(stage == kind and entry < code, "DKSH_STAGE", "shaders", "unexpected stage or entry")
