#!/usr/bin/env python3
"""Verify and inventory the frozen SA-MP 0.3.7-R5 client PE."""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path


EXPECTED_SHA256 = "b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2"
EXPECTED_IMPORT_COUNTS = {
    "ADVAPI32.dll": 4,
    "BASS.dll": 17,
    "COMCTL32.dll": 1,
    "GDI32.dll": 10,
    "KERNEL32.dll": 125,
    "PSAPI.DLL": 1,
    "SHELL32.dll": 1,
    "USER32.dll": 88,
    "WINMM.dll": 2,
    "WSOCK32.dll": 25,
    "d3dx9_25.dll": 46,
}
EXPECTED_SECTIONS = [
    (".text", 0x1000, 0xE33C4, 0xE4000, 0x60000020),
    (".rdata", 0xE5000, 0x18F1E, 0x19000, 0x40000040),
    (".data", 0xFE000, 0x17256C, 0x1B000, 0xC0000040),
    (".rsrc", 0x271000, 0x6B0, 0x1000, 0x40000040),
    (".reloc", 0x272000, 0xB9AE, 0xC000, 0x42000040),
]


def u16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<H", data, offset)[0]


def u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def c_string(data: bytes, offset: int) -> str:
    end = data.index(b"\0", offset)
    return data[offset:end].decode("ascii")


def inspect(path: Path) -> dict[str, object]:
    data = path.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if digest != EXPECTED_SHA256:
        raise ValueError(f"unexpected SHA-256: {digest}")
    if len(data) != 1_204_224:
        raise ValueError(f"unexpected file length: {len(data)}")
    if data[:2] != b"MZ":
        raise ValueError("missing DOS MZ signature")

    pe_offset = u32(data, 0x3C)
    if data[pe_offset : pe_offset + 4] != b"PE\0\0":
        raise ValueError("missing PE signature")

    file_header = pe_offset + 4
    machine = u16(data, file_header)
    section_count = u16(data, file_header + 2)
    timestamp = u32(data, file_header + 4)
    optional_size = u16(data, file_header + 16)
    characteristics = u16(data, file_header + 18)
    optional = file_header + 20

    if u16(data, optional) != 0x10B:
        raise ValueError("image is not PE32")
    if machine != 0x14C or section_count != 5:
        raise ValueError(f"unexpected machine/section count: {machine:#x}/{section_count}")

    entry_rva = u32(data, optional + 16)
    image_base = u32(data, optional + 28)
    image_size = u32(data, optional + 56)
    headers_size = u32(data, optional + 60)
    checksum = u32(data, optional + 64)
    subsystem = u16(data, optional + 68)
    dll_characteristics = u16(data, optional + 70)
    directory_count = u32(data, optional + 92)
    directories = [
        (u32(data, optional + 96 + index * 8), u32(data, optional + 100 + index * 8))
        for index in range(min(directory_count, 16))
    ]

    section_table = optional + optional_size
    sections: list[dict[str, int | str]] = []
    for index in range(section_count):
        offset = section_table + index * 40
        name = data[offset : offset + 8].split(b"\0", 1)[0].decode("ascii")
        sections.append(
            {
                "name": name,
                "virtual_size": u32(data, offset + 8),
                "rva": u32(data, offset + 12),
                "raw_size": u32(data, offset + 16),
                "raw_offset": u32(data, offset + 20),
                "characteristics": u32(data, offset + 36),
            }
        )

    observed_sections = [
        (
            item["name"],
            item["rva"],
            item["virtual_size"],
            item["raw_size"],
            item["characteristics"],
        )
        for item in sections
    ]
    if observed_sections != EXPECTED_SECTIONS:
        raise ValueError("section table differs from frozen R5 expectation")

    def rva_to_offset(rva: int) -> int:
        if rva < headers_size:
            return rva
        for section in sections:
            start = int(section["rva"])
            span = max(int(section["virtual_size"]), int(section["raw_size"]))
            if start <= rva < start + span:
                return int(section["raw_offset"]) + rva - start
        raise ValueError(f"RVA is not file-backed: {rva:#x}")

    import_rva, _ = directories[1]
    descriptor = rva_to_offset(import_rva)
    imports: dict[str, list[str]] = {}
    while True:
        original_thunk = u32(data, descriptor)
        name_rva = u32(data, descriptor + 12)
        first_thunk = u32(data, descriptor + 16)
        if original_thunk == 0 and name_rva == 0 and first_thunk == 0:
            break

        library = c_string(data, rva_to_offset(name_rva))
        thunk = rva_to_offset(original_thunk or first_thunk)
        symbols: list[str] = []
        while True:
            value = u32(data, thunk)
            if value == 0:
                break
            if value & 0x80000000:
                symbols.append(f"ordinal:{value & 0xFFFF}")
            else:
                name_offset = rva_to_offset(value)
                symbols.append(c_string(data, name_offset + 2))
            thunk += 4
        imports[library] = symbols
        descriptor += 20

    import_counts = {name: len(symbols) for name, symbols in imports.items()}
    if import_counts != EXPECTED_IMPORT_COUNTS:
        raise ValueError(f"import surface differs: {import_counts}")

    if directories[0] != (0, 0):
        raise ValueError("unexpected export directory")
    if directories[9] != (0, 0):
        raise ValueError("unexpected TLS directory")
    if directories[13] != (0, 0):
        raise ValueError("unexpected delay-import directory")

    expected_header = {
        "timestamp": 0x6372C39E,
        "entry_rva": 0xCBC90,
        "image_base": 0x10000000,
        "image_size": 0x27E000,
        "headers_size": 0x1000,
        "checksum": 0x12BA34,
        "subsystem": 2,
        "dll_characteristics": 0,
        "characteristics": 0x210E,
    }
    observed_header = {
        "timestamp": timestamp,
        "entry_rva": entry_rva,
        "image_base": image_base,
        "image_size": image_size,
        "headers_size": headers_size,
        "checksum": checksum,
        "subsystem": subsystem,
        "dll_characteristics": dll_characteristics,
        "characteristics": characteristics,
    }
    if observed_header != expected_header:
        raise ValueError(f"PE header differs: {observed_header}")

    return {
        "result": "PASS",
        "path": str(path),
        "sha256": digest,
        "file_size": len(data),
        "header": observed_header,
        "sections": sections,
        "data_directories": {
            "exports": directories[0],
            "imports": directories[1],
            "relocations": directories[5],
            "tls": directories[9],
            "delay_imports": directories[13],
        },
        "imports": imports,
        "import_count": sum(import_counts.values()),
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("dll", type=Path)
    args = parser.parse_args()
    print(json.dumps(inspect(args.dll), indent=2))


if __name__ == "__main__":
    main()
