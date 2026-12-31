"""Build the Breeze 0.15.7 / T15.7 kernel-only update from the repository root."""
from hashlib import sha256
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

# Standard 156-byte GBA boot header field from devkitPro gba-tools/src/gbafix.c.
BOOT_FIELD = bytes.fromhex(
    "24FFAE51699AA2213D84820A84E409AD11248B98C0817F21A352BE199309CE20"
    "10464A4AF82731EC58C7E83382E3CEBF85F4DF94CE4B09C194568AC01372A7FC"
    "9F844D73A3CA9A615897A327FC039876231DC7610304AE56BF38840040A70EFD"
    "FF52FE036F9530F197FBC08560D68025A963BE03014E38E2F9A234FFBB3E0344"
    "780090CB88113A9465C07C6387F03CAFD625E48B380AAC7221D4F807"
)


def require(condition, reason):
    if not condition:
        raise SystemExit(reason)


def checked_file(name, blob):
    actual = subprocess.check_output(["git", "hash-object", name], text=True).strip()
    require(actual == blob, "Unrecognized upstream input: " + name)
    return Path(name).resolve()


if sys.argv[1:] not in ([], ["--b1"], ["--s8"], ["--lynx"]):
    raise SystemExit("Usage: python preview/package.py [--b1 | --s8 | --lynx]")
lynx = sys.argv[1:] in ([],["--lynx"])
s8 = lynx or "--s8" in sys.argv
linker = checked_file("Link_kernel_image.exe", "e03e7c0f9571af3a0c5ea12ccb4d72539bb1f12c")
image = checked_file("image.bin", "5addb1bf45662cec6874b1ea38a983f63c439e99").read_bytes()
subprocess.run([sys.executable, "preview/build.py", *sys.argv[1:]], check=True)
require(not Path("build/build.log").read_bytes().strip(), "Review build/build.log")
code = bytearray(Path("build/air.gba").read_bytes())
require(192 < len(code) < 0x100000 and code[:4] == bytes.fromhex("2e0000ea"), "Bad entry point or size")
require((b"/BREEZE/EMU/s8gba.gba" in code)==s8, "Unexpected Sega profile")
for path in (b"/BREEZE/EMU/lodjurgba.gba", b"/BREEZE/EMU/lynxboot.img"):
    require((path in code)==lynx, "Unexpected Lynx profile")
version = b"Breeze 0.15.7 / T15.7" if lynx else b"Breeze T15.7 / S8" if s8 else b"Breeze T15.7 / B1"
for name in (b"pocketnes.gba", b"jagoombacolor.gba"):
    require(b"/BREEZE/EMU/" + name in code, "Missing external emulator path")
require(not any(tag in code for tag in (b"PocketNES 2013-", b"PocketNES 2020-", b"Jagoomba Color v")), "Embedded emulator found")
require(version in code and b"SD card error. Power off." in code, "Wrong build")
# Same title, code and maker defaults as devkitPro gba_rules.
code[4:160] = BOOT_FIELD
code[160:178] = b"ezairkernel".ljust(12, b"\0") + b"000000"
code[189] = (-25 - sum(code[160:189])) & 255
require(code[178] == 0x96 and (sum(code[160:190]) + 25) % 256 == 0, "Bad header")
# Preserve fixed graphics addresses and total length. Omit Chinese manual
# and all FPGA configuration bytes, starting at cartridge address 0x08195000.
require(len(image) == 0x1066A0, "Unexpected image length")
from theme import resource
image = resource(image)
assets = bytes(0x2648) + image[0x2648:0x95000] + bytes([255]) * 0x716A0
with TemporaryDirectory(dir="build") as folder:
    work = Path(folder)
    (work / "ezairkernel.gba").write_bytes(code)
    (work / "image.bin").write_bytes(assets)
    subprocess.run([str(linker)], cwd=work, input=b"\r\n", check=True, timeout=15)
    package = (work / "ezairkernel.bin").read_bytes()
require(package == code.ljust(0x100000, b"\0") + assets, "Linker output mismatch")
require(len(package) == 0x2066A0, "Incorrect update length")
dest = Path("build/Breeze-0.15.7-T15.7" if lynx else "build/Breeze-T15.7-S8" if s8 else "build/Breeze-T15.7-B1")
dest.mkdir(parents=True, exist_ok=True)
manual = Path("USER_GUIDE.md").read_text(encoding="utf-8")
screens = set(re.findall(r"\(docs/screens/([\w-]+\.png)\)", manual))
require(screens and all((Path("docs/screens") / name).is_file() for name in screens),
        "Missing user guide screenshots")
allowed = {"ezairkernel.bin", "SHA256.txt", "EMULATORS.md", "USER_GUIDE.md", "check_emu.py",
           "LICENSE", "Terminus-OFL.txt", "THIRD_PARTY_NOTICES.md"}
allowed.update("Guide-" + name for name in screens)
for item in dest.iterdir():
    require(item.is_file() and item.name in allowed, f"Unexpected package content: {item}")
target = dest / "ezairkernel.bin"
require(not target.exists() or target.read_bytes() == package, "Existing release differs. Use a new version.")
target.write_bytes(package)
require(target.read_bytes() == package, "Readback failed")
digest = sha256(package).hexdigest()
(dest / "SHA256.txt").write_text(digest + "  ezairkernel.bin\n", encoding="ascii")
# Keep the installer instructions and stand-alone checker paired with this kernel.
profile = "full" if lynx else "s8" if s8 else "b1"
guide = Path("EMULATORS.md").read_text(encoding="utf-8")
guide = guide.replace("Breeze 0.15.7 / T15.7", version.decode()).replace("Breeze-0.15.7-T15.7", dest.name)
checker = Path("preview/check_emu.py").read_text(encoding="utf-8")
checker = checker.replace('PROFILE = "full"', f'PROFILE = "{profile}"')
if not lynx:
    guide = guide[:guide.index("### Atari Lynx")] + guide[guide.index("## T15.7 library controls"):]
    guide = guide.replace(", Atari Lynx", "")
    guide = "".join(line for line in guide.splitlines(True)
                    if not line.startswith(("| Atari Lynx |", "| LodjurGBA", "| **Missing Lynx",
                                            "| **Unsupported Lynx", "Lynx also requires",
                                            "python preview/check_emu.py K:/BREEZE/EMU/lodjur")))
if not s8:
    guide = guide[:guide.index("### Game Gear and Master System")] + guide[guide.index("## T15.7 library controls"):]
    guide = guide.replace(", Game Gear, Master System", "")
    guide = "".join(line for line in guide.splitlines(True)
                    if not line.startswith(("| Game Gear |", "| Master System |", "| S8GBA", "| **Check Sega")))
require(version.decode() in guide and dest.name in guide, "Wrong setup guide")
require(f'PROFILE = "{profile}"' in checker, "Wrong checker profile")
(dest / "EMULATORS.md").write_text(guide, encoding="utf-8")
for name in screens:
    source = Path("docs/screens") / name
    local = "Guide-" + name
    manual = manual.replace("(" + source.as_posix() + ")", "(" + local + ")")
    (dest / local).write_bytes(source.read_bytes())
(dest / "USER_GUIDE.md").write_text(manual, encoding="utf-8")
(dest / "check_emu.py").write_text(checker, encoding="utf-8")
for path in map(Path, ("LICENSE", "Terminus-OFL.txt", "THIRD_PARTY_NOTICES.md")):
    (dest / path.name).write_bytes(path.read_bytes())
print(target, len(package), digest)
