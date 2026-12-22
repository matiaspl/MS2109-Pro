#!/usr/bin/env python3
"""Build or verify a complete 2 KiB MS2109 EEPROM image from compiled code."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONFIG_PATH = ROOT / "config" / "board.json"
HEADER_SIZE = 0x30
CHECKSUM_SIZE = 4
MIN_CODE_SIZE = 5


def load_config() -> dict:
    config = json.loads(CONFIG_PATH.read_text())
    config["magic"] = bytes.fromhex(config["magic"])
    config["hook_flags"] = int(config["hook_flags"], 16)
    config["implemented_hook_mask"] = int(config["implemented_hook_mask"], 16)
    config["config"] = int(config["config"], 16)
    config["header_tail"] = bytes.fromhex(config["bytes_06_through_2f"])
    config["fill_byte"] = int(config["fill_byte"], 16)
    if len(config["magic"]) != 2 or len(config["header_tail"]) != HEADER_SIZE - 6:
        raise ValueError("board.json has an invalid magic or 48-byte header layout")
    size = config["eeprom_size"]
    if size not in (2048, 4096):
        raise ValueError(f"unsupported EEPROM size: {size}")
    if config["hook_flags"] & ~config["implemented_hook_mask"]:
        raise ValueError("board.json enables a callback hook with no source entry")
    return config


def build(code: bytes, config: dict) -> bytes:
    size = config["eeprom_size"]
    max_code = size - HEADER_SIZE - CHECKSUM_SIZE
    if not MIN_CODE_SIZE <= len(code) <= max_code:
        raise ValueError(f"code size {len(code)} outside {MIN_CODE_SIZE}..{max_code}")

    header = bytearray(config["magic"] + len(code).to_bytes(2, "big"))
    header.extend((config["hook_flags"], config["config"]))
    header.extend(config["header_tail"])
    if len(header) != HEADER_SIZE:
        raise AssertionError("internal error: header is not 48 bytes")

    image = bytearray([config["fill_byte"]] * size)
    image[:HEADER_SIZE] = header
    image[HEADER_SIZE : HEADER_SIZE + len(code)] = code
    checksums_at = HEADER_SIZE + len(code)
    header_sum = sum(image[2:HEADER_SIZE]) & 0xFFFF
    code_sum = sum(code) & 0xFFFF
    image[checksums_at : checksums_at + 2] = header_sum.to_bytes(2, "big")
    image[checksums_at + 2 : checksums_at + 4] = code_sum.to_bytes(2, "big")
    validate(bytes(image), config)
    return bytes(image)


def validate(image: bytes, config: dict) -> int:
    if len(image) != config["eeprom_size"]:
        raise ValueError(f"expected {config['eeprom_size']} bytes, got {len(image)}")
    if image[:2] != config["magic"]:
        raise ValueError(f"unexpected magic: {image[:2].hex()}")
    if image[4] != config["hook_flags"]:
        raise ValueError(
            f"hook flags {image[4]:02x} do not match board config "
            f"{config['hook_flags']:02x}"
        )
    if image[5] != config["config"]:
        raise ValueError(
            f"board config byte {image[5]:02x} does not match "
            f"board.json {config['config']:02x}"
        )
    code_size = int.from_bytes(image[2:4], "big")
    max_code = len(image) - HEADER_SIZE - CHECKSUM_SIZE
    if not MIN_CODE_SIZE <= code_size <= max_code:
        raise ValueError(f"invalid code size {code_size}")
    end = HEADER_SIZE + code_size
    stored_header_sum = int.from_bytes(image[end : end + 2], "big")
    stored_code_sum = int.from_bytes(image[end + 2 : end + 4], "big")
    actual_header_sum = sum(image[2:HEADER_SIZE]) & 0xFFFF
    actual_code_sum = sum(image[HEADER_SIZE:end]) & 0xFFFF
    if stored_header_sum != actual_header_sum:
        raise ValueError(
            f"header checksum mismatch: {stored_header_sum:04x} != {actual_header_sum:04x}"
        )
    if stored_code_sum != actual_code_sum:
        raise ValueError(
            f"code checksum mismatch: {stored_code_sum:04x} != {actual_code_sum:04x}"
        )
    return code_size


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--code", type=Path, help="compiled raw CODE bytes, based at 0xCC00")
    group.add_argument("--verify", type=Path, help="validate a complete EEPROM image")
    parser.add_argument("--output", type=Path, help="new output image path (build only)")
    args = parser.parse_args()
    config = load_config()

    if args.verify:
        image = args.verify.read_bytes()
        code_size = validate(image, config)
        print(
            f"valid: {len(image)} bytes, code={code_size}, "
            f"sha256={hashlib.sha256(image).hexdigest()}"
        )
        return

    if args.output is None:
        parser.error("--output is required with --code")
    if args.output.exists():
        parser.error(f"refusing to overwrite existing file: {args.output}")
    image = build(args.code.read_bytes(), config)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(image)
    print(
        f"built: {len(image)} bytes, code={len(args.code.read_bytes())}, "
        f"sha256={hashlib.sha256(image).hexdigest()}"
    )


if __name__ == "__main__":
    main()
