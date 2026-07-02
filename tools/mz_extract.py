#!/usr/bin/env python3
"""Extract reproducible analysis artifacts from an MS-DOS MZ executable."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
from pathlib import Path


HEADER_FIELDS = [
    "e_magic",
    "e_cblp",
    "e_cp",
    "e_crlc",
    "e_cparhdr",
    "e_minalloc",
    "e_maxalloc",
    "e_ss",
    "e_sp",
    "e_csum",
    "e_ip",
    "e_cs",
    "e_lfarlc",
    "e_ovno",
]


def u16(data: bytes, offset: int) -> int:
    return int.from_bytes(data[offset : offset + 2], "little")


def parse_header(data: bytes) -> dict[str, int]:
    if len(data) < 28:
        raise ValueError("file is too small for an MZ header")

    header = {name: u16(data, index * 2) for index, name in enumerate(HEADER_FIELDS)}
    if header["e_magic"] != 0x5A4D:
        raise ValueError("not an MZ executable")

    page_bytes = header["e_cblp"] or 512
    image_size = (header["e_cp"] - 1) * 512 + page_bytes
    header_bytes = header["e_cparhdr"] * 16

    header["file_image_bytes"] = image_size
    header["header_bytes"] = header_bytes
    header["load_image_bytes"] = max(0, image_size - header_bytes)
    header["entry_linear"] = header["e_cs"] * 16 + header["e_ip"]
    header["stack_linear"] = header["e_ss"] * 16 + header["e_sp"]
    return header


def parse_relocations(data: bytes, header: dict[str, int]) -> list[dict[str, int]]:
    relocations: list[dict[str, int]] = []
    table = header["e_lfarlc"]
    for index in range(header["e_crlc"]):
        offset = table + index * 4
        if offset + 4 > len(data):
            raise ValueError(f"relocation {index} points past end of file")
        reloc_offset = u16(data, offset)
        reloc_segment = u16(data, offset + 2)
        image_offset = reloc_segment * 16 + reloc_offset
        file_offset = header["header_bytes"] + image_offset
        relocations.append(
            {
                "index": index,
                "segment": reloc_segment,
                "offset": reloc_offset,
                "image_offset": image_offset,
                "file_offset": file_offset if file_offset < header["file_image_bytes"] else -1,
            }
        )
    return relocations


def ascii_strings(data: bytes, minimum: int) -> list[dict[str, int | str]]:
    pattern = rb"[\x20-\x7e]{" + str(minimum).encode("ascii") + rb",}"
    return [
        {"offset": match.start(), "text": match.group(0).decode("ascii")}
        for match in re.finditer(pattern, data)
    ]


def write_tsv(path: Path, rows: list[dict[str, int]]) -> None:
    with path.open("w", encoding="utf-8", newline="\n") as handle:
        handle.write("index\tsegment\toffset\timage_offset\tfile_offset\n")
        for row in rows:
            file_offset = "" if row["file_offset"] < 0 else f"{row['file_offset']:08x}"
            handle.write(
                f"{row['index']}\t{row['segment']:04x}\t{row['offset']:04x}\t"
                f"{row['image_offset']:05x}\t{file_offset}\n"
            )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "exe",
        nargs="?",
        default="original/game/qmajik/MAJIK.EXE",
        help="path to the MZ executable",
    )
    parser.add_argument(
        "--out-dir",
        default="analysis/disasm/majik",
        help="directory for generated analysis artifacts",
    )
    parser.add_argument("--min-string", type=int, default=4)
    args = parser.parse_args()

    exe = Path(args.exe)
    out_dir = Path(args.out_dir)
    meta_dir = out_dir / "meta"
    raw_dir = out_dir / "raw"
    meta_dir.mkdir(parents=True, exist_ok=True)
    raw_dir.mkdir(parents=True, exist_ok=True)

    data = exe.read_bytes()
    header = parse_header(data)
    image_size = min(header["file_image_bytes"], len(data))
    load_image = data[header["header_bytes"] : image_size]
    relocations = parse_relocations(data, header)
    strings = ascii_strings(data, args.min_string)

    stem = exe.stem.lower()
    metadata = {
        "source": str(exe),
        "sha256": hashlib.sha256(data).hexdigest(),
        "file_bytes": len(data),
        "header": header,
        "relocation_count": len(relocations),
        "string_count": len(strings),
        "artifacts": {
            "load_image": f"raw/{stem}_load.bin",
            "relocations": "meta/relocations.tsv",
            "strings": "meta/strings.tsv",
        },
    }

    (raw_dir / f"{stem}_load.bin").write_bytes(load_image)
    write_tsv(meta_dir / "relocations.tsv", relocations)

    with (meta_dir / "strings.tsv").open("w", encoding="utf-8", newline="\n") as handle:
        handle.write("file_offset\ttext\n")
        for item in strings:
            text = str(item["text"]).replace("\\", "\\\\").replace("\t", "\\t")
            handle.write(f"{item['offset']:08x}\t{text}\n")

    with (meta_dir / "mz-header.json").open("w", encoding="utf-8", newline="\n") as handle:
        json.dump(metadata, handle, indent=2)
        handle.write("\n")

    print(json.dumps(metadata, indent=2))


if __name__ == "__main__":
    main()
