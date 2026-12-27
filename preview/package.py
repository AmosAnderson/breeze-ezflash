"""Build the Breeze 0.6.1 / T6.1 kernel-only update from the repository root."""
from hashlib import sha256
from pathlib import Path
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


linker = checked_file("Link_kernel_image.exe", "e03e7c0f9571af3a0c5ea12ccb4d72539bb1f12c")
image = checked_file("image.bin", "5addb1bf45662cec6874b1ea38a983f63c439e99").read_bytes()
subprocess.run([sys.executable, "preview/build.py"], check=True)
require(not Path("build/build.log").read_bytes().strip(), "Review build/build.log")
code = bytearray(Path("build/air.gba").read_bytes())
require(192 < len(code) < 0x100000 and code[:4] == bytes.fromhex("2e0000ea"), "Bad entry point or size")
require(b"Breeze 0.6.1 / T6.1" in code and b"SD card error. Power off." in code, "Wrong build")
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
dest = Path("release/Breeze-0.6.1-T6.1")
dest.mkdir(parents=True, exist_ok=True)
target = dest / "ezairkernel.bin"
require(not target.exists() or target.read_bytes() == package, "Existing release differs. Use a new version.")
target.write_bytes(package)
require(target.read_bytes() == package, "Readback failed")
digest = sha256(package).hexdigest()
(dest / "SHA256.txt").write_text(digest + "  ezairkernel.bin\n", encoding="ascii")
print(target, len(package), digest)
