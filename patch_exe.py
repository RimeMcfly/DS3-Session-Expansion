#!/usr/bin/env python3
"""DarkSoulsIII.exe 7-player experiment patcher (offline, file-to-file).

Reads an input exe, verifies every expected original immediate, applies
the 12 patch groups (15 sites; P12 is hook-only and not applied here),
and writes a NEW file. Never overwrites the input.

Usage:
    python patch_exe.py DarkSoulsIII.exe DarkSoulsIII_7p.exe [--dry-run]

Back up your original exe first. This is an unverified experiment:
see README.md. Private sessions only; do not use on official servers.
"""
import argparse
import hashlib
import struct
import sys
from pathlib import Path

# id, RVA, immOffset, immSize, expectedOld, newValue, note
# Source: reports/peer-index-alloc.md §4/§7, dll/src/patches.h
PATCHES = [
    ("P01", 0x5950F4, 1, 4, 0x2EA0, 0x37F0, "PlayerGameData alloc size"),
    ("P02", 0x595105, 2, 4, 5, 6, "construct count / occupancy size"),
    ("P03", 0x595156, 3, 1, 5, 6, "construct loop cmp"),
    ("P04", 0x597100, 1, 4, 5, 6, "getMaxRemotePlayers"),
    ("P05", 0x596A64, 2, 1, 4, 5, "resetNetPlayer"),
    ("P06", 0x596E6C, 3, 1, 5, 6, "findFreeSlot"),
    ("P07", 0x5989C0, 2, 1, 4, 5, "markUsed"),
    ("P08", 0x597140, 2, 1, 4, 5, "getPlayerGameData(index)"),
    ("P09", 0x597312, 2, 1, 4, 5, "getPlayerGameDataByPeer"),
    ("P10a", 0x597379, 2, 1, 5, 6, "lookup loop"),
    ("P10b", 0x597A49, 2, 1, 5, 6, "lookup loop"),
    ("P10c", 0x598999, 2, 1, 5, 6, "lookup loop"),
    ("P11a", 0x78C90C, 2, 1, 5, 6, "cleanup loop"),
    ("P11b", 0x78CF39, 2, 1, 5, 6, "cleanup loop"),
    ("P11c", 0x8FDB9E, 2, 1, 5, 6, "cleanup loop"),
    # P12: occupancy/D5 6th-byte init — hook-only, intentionally absent.
]


def parse_sections(data: bytes):
    if data[:2] != b"MZ":
        raise ValueError("not a PE file (no MZ)")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a PE file (no PE signature)")
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe + 20)[0]
    sec_off = pe + 24 + opt_size
    sections = []
    for i in range(nsec):
        off = sec_off + i * 40
        vsize, vaddr, raw_size, raw_ptr = struct.unpack_from("<IIII", data, off + 8)
        sections.append((vaddr, max(vsize, raw_size), raw_ptr, raw_size))
    return sections


def rva_to_offset(sections, rva: int) -> int:
    for vaddr, vspan, raw_ptr, raw_size in sections:
        if vaddr <= rva < vaddr + vspan:
            delta = rva - vaddr
            if delta >= raw_size:
                raise ValueError(f"RVA {rva:#x} is in zero-fill tail, not in file")
            return raw_ptr + delta
    raise ValueError(f"RVA {rva:#x} not in any section")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("input", type=Path)
    ap.add_argument("output", type=Path)
    ap.add_argument("--dry-run", action="store_true", help="verify only, write nothing")
    args = ap.parse_args()

    if args.input.resolve() == args.output.resolve():
        print("refusing: output must differ from input (never overwrite original)")
        return 2
    if args.output.exists() and not args.dry_run:
        print(f"refusing: {args.output} already exists; pick a new name")
        return 2

    data = bytearray(args.input.read_bytes())
    print(f"input  {args.input}  {len(data)} bytes")
    print(f"sha256 {hashlib.sha256(data).hexdigest()}")
    print("reminder: keep a backup of the original exe before testing.")
    sections = parse_sections(bytes(data))

    failures = []
    for pid, rva, imm_off, imm_size, old, new, note in PATCHES:
        off = rva_to_offset(sections, rva + imm_off)
        cur = int.from_bytes(data[off:off + imm_size], "little", signed=True)
        status = "ok" if cur == old else "MISMATCH"
        print(f"{pid:5s} exe+{rva:X}+{imm_off} file@{off:#x} {cur} -> {new}  {status}  {note}")
        if cur != old:
            failures.append(pid)
            continue
        data[off:off + imm_size] = new.to_bytes(imm_size, "little", signed=True)

    if failures:
        print(f"aborted: {len(failures)} site(s) mismatched {failures}; nothing written.")
        print("wrong game version or already patched?")
        return 1
    if args.dry_run:
        print("dry-run: all 15 sites verified, nothing written.")
        return 0
    args.output.write_bytes(data)
    print(f"output {args.output}  {len(data)} bytes")
    print(f"sha256 {hashlib.sha256(data).hexdigest()}")
    print("note: P12 (6th-byte init) and the two hooks are DLL-only; "
          "EXE patch alone is not a complete 7-player build. See README.md.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
