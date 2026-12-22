"""Offline inputs for the ROM tests. No USB access."""
from pathlib import Path
from build_patch import validate
root = Path(__file__).resolve().parents[2]
factory = (root/'backups/ms2109-original.bin').read_bytes()
rom = (root/'backups/ms2109-maskrom.bin').read_bytes()
image = Path('build/ms2109-source-eeprom.bin').read_bytes()
assert validate(image) == 1994
