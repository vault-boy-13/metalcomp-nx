"""Reproducible local banner/NACP identity, from the exact verified original disc."""
from __future__ import annotations

import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess

from gc_input.identify import file_sha256

BNR_SHA256 = "d1aab9e7c2b34c8fdf1724fc0e9a886ae4c3b2479e6d79fd340f42c009bba4b7"
AUTHOR = "vault-boy-13"  # Same NACP author convention as Scrapcomp NX, not the original publisher.


def read_banner(verified):
    pin = verified["verifiedFile"]
    path = Path(pin["path"])
    def same(st):
        return (st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns) == (
            pin["device"], pin["inode"], pin["size"], pin["mtimeNs"])
    with path.open("rb") as f:
        if not same(os.fstat(f.fileno())):
            raise ValueError("Verified disc changed before opening.bnr extraction")
        f.seek(0x424)
        off, size = struct.unpack(">2I", f.read(8))
        if off + size > pin["size"] or not 12 <= size <= 1 << 20:
            raise ValueError("Invalid FST extent")
        f.seek(off)
        fst = f.read(size)
        root, parent, count = struct.unpack_from(">3I", fst)
        if root >> 24 != 1 or parent or count < 2 or count * 12 > size:
            raise ValueError("Invalid FST root")
        names = fst[count * 12:]
        matches = []
        for i in range(1, count):
            kind, start, length = struct.unpack_from(">3I", fst, i * 12)
            if kind >> 24:
                continue
            index = kind & 0xFFFFFF
            end = names.find(b"\0", index)
            if end < 0:
                raise ValueError("Invalid FST name")
            if names[index:end] == b"opening.bnr":
                matches.append((start, length))
        if len(matches) != 1:
            raise ValueError("Expected one original opening.bnr")
        start, length = matches[0]
        if length != 0x1960 or start + length > pin["size"]:
            raise ValueError("Invalid pinned BNR1 extent")
        f.seek(start)
        banner = f.read(length)
        if not same(os.fstat(f.fileno())):
            raise ValueError("Verified disc changed during opening.bnr extraction")
    if not same(path.stat()) or banner[:4] != b"BNR1" or hashlib.sha256(banner).hexdigest() != BNR_SHA256:
        raise ValueError("Unexpected original USA revision-0 banner identity")
    fields = {}
    for name, pos, size in (("shortTitle", 0x1820, 32), ("shortMaker", 0x1840, 32),
                             ("title", 0x1860, 64), ("maker", 0x18A0, 64),
                             ("originalDescription", 0x18E0, 128)):
        fields[name] = banner[pos:pos + size].split(b"\0", 1)[0].decode("ascii").strip()
    if not fields["title"] or not fields["maker"]:
        raise ValueError("Missing original banner title or maker")
    return banner, dict(fields, inputOffset=start, inputBytes=length, inputSha256=BNR_SHA256, format="BNR1")


def decode_rgb5a3(banner):
    # GCN banner storage is RGB5A3, big-endian in 4x4 tiles (96x32).
    w, h = 96, 32
    result = bytearray(w * h * 3)
    pos = 0x20
    for by in range(0, h, 4):
        for bx in range(0, w, 4):
            for y in range(4):
                for x in range(4):
                    v = struct.unpack_from(">H", banner, pos)[0]
                    pos += 2
                    if v & 0x8000:
                        rgb = [((v >> shift) & 31) * 255 // 31 for shift in (10, 5, 0)]
                        a = 255
                    else:
                        rgb = [((v >> shift) & 15) * 17 for shift in (8, 4, 0)]
                        a = ((v >> 12) & 7) * 255 // 7
                    # JPEG has no alpha, so composite the original pixels on black.
                    k = ((by + y) * w + bx + x) * 3
                    result[k:k + 3] = bytes((c * a + 127) // 255 for c in rgb)
    if pos != 0x1820:
        raise ValueError("Banner image span differs from BNR1")
    return bytes(result)


def jpeg_size(data):
    if data[:2] != b"\xff\xd8" or data[-2:] != b"\xff\xd9":
        raise ValueError("Not a complete JPEG")
    pos = 2
    while pos < len(data) - 4:
        if data[pos] != 0xFF:
            raise ValueError("Malformed JPEG headers")
        while data[pos] == 0xFF:
            pos += 1
        marker = data[pos]
        pos += 1
        if marker in {0xD8, 0xD9} or 0xD0 <= marker <= 0xD7:
            continue
        length = struct.unpack_from(">H", data, pos)[0]
        if length < 2 or pos + length > len(data):
            raise ValueError("Malformed JPEG segment")
        if marker in {0xC0, 0xC1, 0xC2}:
            h, w = struct.unpack_from(">HH", data, pos + 3)
            return w, h
        pos += length
    raise ValueError("JPEG lacks size")


def generate(verified, work, roots, logs, env, version, nacptool):
    from nx.repro import run, write_json
    banner, info = read_banner(verified)
    rgb = decode_rgb5a3(banner)
    # Use installed converter only; Chocolatey shim is avoided when its actual binary is present.
    located = shutil.which("ffmpeg", path=env.get("PATH"))
    candidate = Path(os.environ.get("ChocolateyInstall", "C:/ProgramData/chocolatey")) / "lib/ffmpeg/tools/ffmpeg/bin/ffmpeg.exe"
    converter = candidate.resolve() if candidate.is_file() else Path(located).resolve() if located else None
    if not converter or not converter.is_file():
        raise ValueError("Installed ffmpeg required for original local banner JPEG")
    cv = run(roots, logs, [converter, "-version"], env, timeout=30).splitlines()[0]
    icon, nacp = work / "metalcomp-nx.jpg", work / "metalcomp-nx.nacp"
    cmd = [str(converter), "-nostdin", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
           "-video_size", "96x32", "-i", "pipe:0", "-frames:v", "1",
           "-vf", "scale=256:85:flags=lanczos,pad=256:256:0:85:color=black,format=yuvj420p",
           "-q:v", "2", "-map_metadata", "-1", "-threads", "1", "-update", "1", str(icon)]
    result = subprocess.run(cmd, cwd=work, env=env, input=rgb, capture_output=True, timeout=30)
    logs.append({"args": cmd, "status": result.returncode, "log": result.stderr.decode("utf-8", "replace")})
    write_json(work / "commands.json", logs)
    if result.returncode or jpeg_size(icon.read_bytes()) != (256, 256) or icon.stat().st_size > 131072:
        raise ValueError("Original banner to NRO icon conversion failed")
    run(roots, logs, [nacptool, "--create", info["title"], AUTHOR, version, nacp], env)
    data = nacp.read_bytes()
    if len(data) != 16384:
        raise ValueError("Invalid NACP size")
    for lang in range(16):
        entry = data[lang*768:(lang+1)*768]
        if any(entry) and (entry[:512].split(b"\0")[0].decode() != info["title"] or
                           entry[512:].split(b"\0")[0].decode() != AUTHOR):
            raise ValueError("NACP language identity differs from original title/author convention")
    if not any(data[:768]) or data[0x3060:0x3070].split(b"\0")[0].decode() != version:
        raise ValueError("NACP title/version absent")
    info.update(nacpTitle=info["title"], nacpAuthor=AUTHOR, nacpVersion=version,
                descriptionField="NACP has no arbitrary description; author field mirrors Scrapcomp NX",
                iconWidth=256, iconHeight=256, iconContentWidth=256, iconContentHeight=85,
                iconSha256=file_sha256(icon), nacpSha256=file_sha256(nacp),
                converter=converter.name, converterSha256=file_sha256(converter), converterVersion=cv)
    return icon, nacp, info


def verify_assets(nro, icon, nacp):
    raw = nro.read_bytes()
    base = struct.unpack_from("<I", raw, 0x18)[0]
    aset = raw[base:]
    if aset[:8] != b"ASET\0\0\0\0":
        raise ValueError("Missing NRO asset section")
    io, il, no, nl = struct.unpack_from("<4Q", aset, 8)
    if aset[io:io+il] != icon.read_bytes() or aset[no:no+nl] != nacp.read_bytes():
        raise ValueError("NRO ASET icon/NACP bytes differ from generated identity")
