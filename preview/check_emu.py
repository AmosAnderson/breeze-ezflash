"""Check local EZ-FLASH Air Breeze T13.2 emulator files without running them."""
import argparse
import hashlib
from pathlib import Path
import zlib

PROFILE = "full"
CODES = {"pocketnes.gba": b"PNES", "jagoombacolor.gba": b"GMBC",
         "gggba.gba": b"GGGE", "smsgba.gba": b"SMSE",
         "s8gba.gba": b"S8GE", "lodjurgba.gba": b"LODE"}


def validate(name, data):
    name = name.lower()
    if (PROFILE == "b1" and name in ("s8gba.gba", "gggba.gba", "smsgba.gba")) or (
            PROFILE != "full" and name in ("lodjurgba.gba", "lynxboot.img")):
        raise ValueError(f"{name} is unavailable in the {PROFILE.upper()} kernel profile")
    size = len(data)
    if name == "lynxboot.img":
        if size != 512 or zlib.crc32(data) != 0x0D973C9D:
            raise ValueError("expected 512-byte Lynx BIOS with CRC32 0D973C9D")
        return "Lynx BIOS"
    if name not in CODES:
        raise ValueError("use the SD filename for the intended emulator")
    if not 196 <= size <= 262144 or size % 4:
        raise ValueError("expected 196 through 262144 bytes, divisible by four")
    entry = 8 + int.from_bytes(data[:3], "little") * 4
    if data[3] != 0xea or not 192 <= entry < size:
        raise ValueError("expected ARM B into executable after header")
    if zlib.crc32(data[4:160]) != 0xd0beb55e:
        raise ValueError("invalid GBA boot field")
    if data[0xb2] != 0x96:
        raise ValueError("invalid fixed byte")
    if data[0xac:0xb0] != CODES[name]:
        raise ValueError("expected game code " + CODES[name].decode())
    if (sum(data[0xa0:0xbe]) + 25) & 255:
        raise ValueError("invalid GBA header checksum")
    if name == "pocketnes.gba":
        if size == 85048 and zlib.crc32(data) == 0xd2070c1f:
            return "2013 RTC patch"
        if (size == 143220 and zlib.crc32(data[:131072]) == 0x06ac0e1f
                and zlib.crc32(data[131072:]) == 0xf826bdf4):
            return "2020 RTC patch"
    return "copied unchanged"


def main():
    parser = argparse.ArgumentParser(description=f"{__doc__} Kernel profile {PROFILE.upper()}.")
    parser.add_argument("files", nargs="+", type=Path)
    failed = False
    for path in parser.parse_args().files:
        try:
            with path.open("rb") as f:
                data = f.read(262145)
            result = validate(path.name, data)
        except (OSError, ValueError) as exc:
            print(f"FAIL {path}  {exc}")
            failed = True
        else:
            print(f"PASS {path}  {len(data)} bytes  {result}  SHA-256 {hashlib.sha256(data).hexdigest()}")
    print("Checks file structure only. Verify the source and append format separately.")
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
