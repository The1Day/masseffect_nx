#!/usr/bin/env python3
"""Inspect the user-supplied Mass Effect APK and external assets archive.

Uses only Python's standard library. It prints metadata and symbol names; it
does not extract or upload copyrighted game data.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

EXPECTED_PACKAGE = "com.ea.games.meinfiltrator_gamepad"
EXPECTED_SO = "lib/armeabi/libMassEffect.so"
REFERENCE_SHA1 = "ea58b733d3d267ab639431b50539542faa43f0d0"
REFERENCE_SO_SHA256 = "deb5d808c398e327edaebc765ac1abf9feaf3ecf1bc7252de02bb9146c4fb62a"
REFERENCE_EAMCORE_SIZE = 3119
REFERENCE_EAMCORE_SHA256 = "d5b49184291c9a56928481380e19e8ead7f2df7b031201ffad52d8f374e05335"
REFERENCE_CRITICAL_REGIONS_SHA256 = "14ff0a82e3c073dacb3578f8b1025045e470d9c846cf827db6a7ba110899f8e5"
# Ordered (file offset, byte count) pairs from the Linux ARM donor manifest.
# The digest is SHA-256 over the concatenated bytes in this exact order.
REFERENCE_CRITICAL_REGIONS = (
    (5777644, 4),
    (5777648, 4),
    (5777668, 4),
    (5777688, 4),
    (5777708, 4),
    (5777712, 4),
    (5777732, 4),
    (5796244, 4),
    (5796252, 4),
    (5796264, 4),
    (5801980, 4),
    (5801984, 4),
    (5801988, 4),
    (5802600, 4),
    (5802716, 4),
    (5830896, 4),
    (5830904, 4),
    (5830908, 4),
    (5830916, 4),
    (5830920, 4),
    (5830924, 4),
    (5831008, 4),
    (5831016, 4),
    (5831020, 4),
    (5831028, 4),
    (5831036, 4),
    (5831040, 4),
    (5839564, 4),
    (5839568, 4),
    (2277228, 4),
    (2276328, 4),
    (2273812, 4),
    (1850748, 4),
    (8089320, 4),
    (7143964, 4),
    (6433704, 4),
    (6450228, 4),
    (6454360, 4),
    (4252444, 4),
    (2605636, 4),
    (2615660, 4),
    (3200756, 64),
    (2359292, 64),
)


def c_string(data: bytes, offset: int) -> str:
    if offset < 0 or offset >= len(data):
        return ""
    end = data.find(b"\0", offset)
    if end < 0:
        end = len(data)
    return data[offset:end].decode("utf-8", errors="replace")


def hash_file(path: Path, algorithm: str) -> str:
    h = hashlib.new(algorithm)
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def apk_badging(apk: Path) -> None:
    """Use Android SDK tools if present; do not make them mandatory."""
    aapt = shutil.which("aapt")
    if aapt:
        result = subprocess.run(
            [aapt, "dump", "badging", str(apk)],
            text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            check=False,
        )
        line = next((x for x in result.stdout.splitlines() if x.startswith("package:")), None)
        print("Manifest:", line if line else "aapt did not report a package")
        return

    apkanalyzer = shutil.which("apkanalyzer")
    if apkanalyzer:
        for label, command in (
            ("package", "application-id"),
            ("versionCode", "version-code"),
            ("versionName", "version-name"),
        ):
            result = subprocess.run(
                [apkanalyzer, "manifest", command, str(apk)],
                text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                check=False,
            )
            print(f"Manifest {label}: {result.stdout.strip() or 'unavailable'}")
        return

    print("Manifest: not parsed (install Android SDK aapt or apkanalyzer for this check)")


def parse_elf32(data: bytes) -> dict:
    if len(data) < 52 or data[:4] != b"\x7fELF":
        raise ValueError("not an ELF file or file is too short")
    ident = data[:16]
    if ident[4] != 1:
        raise ValueError(f"ELF class is {ident[4]}, expected ELF32 (1)")
    if ident[5] != 1:
        raise ValueError(f"ELF byte order is {ident[5]}, expected little-endian (1)")

    hdr = struct.unpack_from("<16sHHIIIIIHHHHHH", data, 0)
    (_, e_type, e_machine, e_version, e_entry, e_phoff, e_shoff, e_flags,
     e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx) = hdr

    def bounded(offset: int, size: int, what: str) -> bytes:
        if offset < 0 or size < 0 or offset + size > len(data):
            raise ValueError(f"{what} is outside the ELF file")
        return data[offset:offset + size]

    loads = []
    dyn_segments = []
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p = struct.unpack("<IIIIIIII", bounded(off, 32, f"program header {i}"))
        p_type, p_offset, p_vaddr, _p_paddr, p_filesz, p_memsz, p_flags, p_align = p
        if p_type == 1:  # PT_LOAD
            loads.append((p_vaddr, p_vaddr + p_memsz, p_offset, p_filesz, p_flags))
        elif p_type == 2:  # PT_DYNAMIC
            dyn_segments.append((p_offset, p_filesz))

    sections = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        s = struct.unpack("<IIIIIIIIII", bounded(off, 40, f"section header {i}"))
        sections.append(s)

    shstr = b""
    if e_shstrndx < len(sections):
        sh = sections[e_shstrndx]
        shstr = bounded(sh[4], sh[5], "section-name string table")

    named_sections = {}
    for i, s in enumerate(sections):
        name = c_string(shstr, s[0])
        if name:
            named_sections[name] = (i, s)

    dynamic_needed = []
    soname = None
    dynsym = named_sections.get(".dynsym")
    dynstr = named_sections.get(".dynstr")

    if ".dynamic" in named_sections and dynstr:
        ds = dynstr[1]
        strings = bounded(ds[4], ds[5], ".dynstr")
        dsec = named_sections[".dynamic"][1]
        ent = dsec[9] or 8
        raw = bounded(dsec[4], dsec[5], ".dynamic")
        for off in range(0, len(raw) - 7, ent):
            tag, val = struct.unpack_from("<iI", raw, off)
            if tag == 0:
                break
            if tag == 1:
                dynamic_needed.append(c_string(strings, val))
            elif tag == 14:
                soname = c_string(strings, val)

    imports, exports = [], []
    if dynsym and dynstr:
        syms = dynsym[1]
        strs = dynstr[1]
        strings = bounded(strs[4], strs[5], ".dynstr")
        ent = syms[9] or 16
        raw = bounded(syms[4], syms[5], ".dynsym")
        for off in range(0, len(raw) - 15, ent):
            st_name, st_value, st_size, st_info, st_other, st_shndx = struct.unpack_from(
                "<IIIBBH", raw, off
            )
            name = c_string(strings, st_name)
            if not name:
                continue
            binding = st_info >> 4
            sym_type = st_info & 0x0F
            item = {
                "name": name,
                "binding": binding,
                "type": sym_type,
                "value": st_value,
                "size": st_size,
            }
            if st_shndx == 0:
                if binding in (1, 2):  # GLOBAL / WEAK
                    imports.append(item)
            elif binding != 0:  # not LOCAL
                exports.append(item)

    load_start = min((x[0] for x in loads), default=0)
    load_end = max((x[1] for x in loads), default=0)
    float_abi = (
        "hard-float flag" if e_flags & 0x400 else
        "soft-float flag" if e_flags & 0x200 else
        "no explicit soft/hard-float flag"
    )

    return {
        "type": e_type,
        "machine": e_machine,
        "entry": e_entry,
        "flags": e_flags,
        "float_abi": float_abi,
        "loads": loads,
        "load_start": load_start,
        "load_end": load_end,
        "load_span": max(0, load_end - load_start),
        "needed": sorted(set(x for x in dynamic_needed if x)),
        "soname": soname,
        "imports": sorted(imports, key=lambda x: x["name"]),
        "exports": sorted(exports, key=lambda x: x["name"]),
    }


def critical_regions_sha256(data: bytes) -> str:
    h = hashlib.sha256()
    for offset, size in REFERENCE_CRITICAL_REGIONS:
        end = offset + size
        if offset < 0 or end > len(data):
            raise ValueError(
                f"critical region 0x{offset:x}+{size} outside library ({len(data)} bytes)"
            )
        h.update(data[offset:end])
    return h.hexdigest()


def inspect_apk(apk: Path) -> None:
    print("=== APK ===")
    print("File:", apk)
    print("Size:", apk.stat().st_size)
    print("SHA1:", hash_file(apk, "sha1"))
    print("SHA256:", hash_file(apk, "sha256"))
    print("Reference SHA1:", REFERENCE_SHA1)
    print("Reference match:", hash_file(apk, "sha1").lower() == REFERENCE_SHA1.lower())
    apk_badging(apk)

    with zipfile.ZipFile(apk) as archive:
        names = set(archive.namelist())
        ini_paths = sorted(n for n in names if Path(n).name.lower() == "eamcore.ini")
        print("EAMCore.ini entries in APK:", ini_paths or "none")
        for ini_path in ini_paths:
            ini_data = archive.read(ini_path)
            ini_sha256 = hashlib.sha256(ini_data).hexdigest()
            print(
                f"  {ini_path}: size={len(ini_data)}, SHA256={ini_sha256}, "
                f"reference size match={len(ini_data) == REFERENCE_EAMCORE_SIZE}, "
                f"reference SHA256 match={ini_sha256.lower() == REFERENCE_EAMCORE_SHA256}"
            )

        so_path = EXPECTED_SO if EXPECTED_SO in names else None
        if so_path is None:
            candidates = sorted(n for n in names if n.endswith("/libMassEffect.so") or n == "libMassEffect.so")
            print(f"Required library path {EXPECTED_SO}: NOT FOUND")
            print("Other libMassEffect.so entries:", candidates or "none")
            return
        info = archive.getinfo(so_path)
        so_data = archive.read(so_path)
        print("Library:", so_path)
        print("Library size:", info.file_size)
        print("Library SHA1:", hashlib.sha1(so_data).hexdigest())
        so_sha256 = hashlib.sha256(so_data).hexdigest()
        print("Library SHA256:", so_sha256)
        print("Reference library SHA256:", REFERENCE_SO_SHA256)
        print("Reference library SHA256 match:", so_sha256.lower() == REFERENCE_SO_SHA256)
        critical_sha256 = critical_regions_sha256(so_data)
        print("Critical regions count:", len(REFERENCE_CRITICAL_REGIONS))
        print("Critical regions SHA256:", critical_sha256)
        print("Reference critical regions SHA256:", REFERENCE_CRITICAL_REGIONS_SHA256)
        print("Reference critical regions match:", critical_sha256.lower() == REFERENCE_CRITICAL_REGIONS_SHA256)

    try:
        elf = parse_elf32(so_data)
    except ValueError as exc:
        print("ELF parse error:", exc)
        return

    type_names = {1: "REL", 2: "EXEC", 3: "DYN"}
    machine_names = {40: "ARM"}
    print("ELF class: ELF32")
    print("ELF byte order: little-endian")
    print("ELF type:", type_names.get(elf["type"], elf["type"]))
    print("ELF machine:", machine_names.get(elf["machine"], elf["machine"]))
    print("ELF entry: 0x%08x" % elf["entry"])
    print("ELF flags: 0x%08x (%s)" % (elf["flags"], elf["float_abi"]))
    print("PT_LOAD range: 0x%08x .. 0x%08x" % (elf["load_start"], elf["load_end"]))
    print("PT_LOAD span:", elf["load_span"])
    print("DT_SONAME:", elf["soname"] or "(none)")
    print("DT_NEEDED:", ", ".join(elf["needed"]) or "(none)")
    print(f"Undefined global/weak symbols ({len(elf['imports'])}):")
    for item in elf["imports"]:
        weak = " weak" if item["binding"] == 2 else ""
        print(f"  {item['name']}{weak}")
    print(f"Defined exported symbols ({len(elf['exports'])}):")
    for item in elf["exports"]:
        if item["name"].startswith(("JNI_OnLoad", "Java_", "ANativeActivity")):
            print(f"  {item['name']} (value=0x{item['value']:08x}, size={item['size']})")


def inspect_assets(path: Path) -> None:
    print("\n=== EXTERNAL ASSETS ARCHIVE ===")
    print("File:", path)
    print("Size:", path.stat().st_size)
    with zipfile.ZipFile(path) as archive:
        files = [x for x in archive.infolist() if not x.is_dir()]
        names = [x.filename.replace("\\", "/").lstrip("./") for x in files]
        print("Files:", len(files))
        print("Uncompressed bytes:", sum(x.file_size for x in files))
        ini = [n for n in names if n.lower().endswith("eamcore.ini")]
        published = [n for n in names if "/published/" in ("/" + n.lower()) or n.lower().startswith("published/")]
        print("EAMCore.ini candidates:", ini or "none")
        print("published/ files:", len(published))
        published_bytes = sum(
            info.file_size for info in files
            if "/published/" in ("/" + info.filename.replace("\\", "/").lower())
            or info.filename.replace("\\", "/").lower().startswith("published/")
        )
        print("published/ uncompressed bytes:", published_bytes)
        print("Reference published minimum: 1000 files / 254000000 bytes")
        print("Published minimum satisfied:", len(published) >= 1000 and published_bytes >= 254000000)
        print("Reference asset files:")
        for rel, expected_size in (
            ("data/level_index.prefabs.sb", 6101),
            ("data/weapons.prefabs.sb", 28029),
        ):
            matches = [
                info for info in files
                if info.filename.replace("\\", "/").lower().endswith("/published/" + rel)
                or info.filename.replace("\\", "/").lower() == "published/" + rel
            ]
            if matches:
                for info in matches:
                    print(f"  {info.filename}: size={info.file_size}, expected={expected_size}, match={info.file_size == expected_size}")
            else:
                print(f"  {rel}: NOT FOUND")
        print("First 40 entries:")
        for name in names[:40]:
            print("  ", name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apk", required=True, type=Path, help="Mass Effect Gamepad APK")
    parser.add_argument("--assets", type=Path, help="separate assets ZIP, if supplied")
    args = parser.parse_args()

    if not args.apk.is_file():
        parser.error(f"APK does not exist: {args.apk}")
    inspect_apk(args.apk)
    if args.assets:
        if not args.assets.is_file():
            parser.error(f"assets archive does not exist: {args.assets}")
        inspect_assets(args.assets)
    return 0


if __name__ == "__main__":
    sys.exit(main())
