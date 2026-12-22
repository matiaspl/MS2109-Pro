#!/usr/bin/env python3
"""Convert the linked overlay's Intel HEX records to raw CODE bytes."""

from __future__ import annotations

import argparse
from pathlib import Path


CODE_BASE = 0xCC00
FILL = 0xFF


def parse_hex(path: Path) -> dict[int, int]:
    memory: dict[int, int] = {}
    saw_eof = False
    for line_number, raw_line in enumerate(path.read_text().splitlines(), 1):
        line = raw_line.strip()
        if not line:
            continue
        if not line.startswith(":"):
            raise ValueError(f"line {line_number}: missing Intel HEX start marker")
        record = bytes.fromhex(line[1:])
        if len(record) < 5 or len(record) != record[0] + 5:
            raise ValueError(f"line {line_number}: invalid record length")
        if sum(record) & 0xFF:
            raise ValueError(f"line {line_number}: checksum mismatch")
        count = record[0]
        address = int.from_bytes(record[1:3], "big")
        kind = record[3]
        data = record[4 : 4 + count]
        if kind == 0x00:
            for offset, value in enumerate(data):
                absolute = address + offset
                if absolute in memory:
                    raise ValueError(f"line {line_number}: overlapping address 0x{absolute:04X}")
                memory[absolute] = value
        elif kind == 0x01:
            if count or address:
                raise ValueError(f"line {line_number}: malformed EOF record")
            saw_eof = True
            break
        else:
            raise ValueError(f"line {line_number}: unsupported record type 0x{kind:02X}")

    if not saw_eof:
        raise ValueError("missing Intel HEX EOF record")
    if not memory:
        raise ValueError("Intel HEX contains no CODE bytes")
    if min(memory) != CODE_BASE:
        raise ValueError(f"CODE must begin at 0x{CODE_BASE:04X}, got 0x{min(memory):04X}")
    if max(memory) >= 0x10000:
        raise ValueError("CODE exceeds the 8051 16-bit address space")
    return memory


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="linked SDCC Intel HEX file")
    parser.add_argument("output", type=Path, help="raw CODE output path")
    args = parser.parse_args()

    memory = parse_hex(args.input)
    code = bytes(memory.get(address, FILL) for address in range(CODE_BASE, max(memory) + 1))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(code)
    print(f"converted: CODE 0x{CODE_BASE:04X}..0x{max(memory):04X}, {len(code)} bytes")


if __name__ == "__main__":
    main()
