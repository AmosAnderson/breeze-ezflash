"""Check the guide and checker alongside each of the three packaged kernels."""
from hashlib import sha256
from pathlib import Path
import runpy

for folder, label, profile in [
        ("Breeze-0.13.3-T13.3", "Breeze 0.13.3 / T13.3", "full"),
        ("Breeze-T13.3-S8", "Breeze T13.3 / S8", "s8"),
        ("Breeze-T13.3-B1", "Breeze T13.3 / B1", "b1")]:
    dest = Path("build") / folder
    kernel = (dest / "ezairkernel.bin").read_bytes()
    assert sha256(kernel).hexdigest() == (dest / "SHA256.txt").read_text().split()[0]
    for notice in ("LICENSE", "Terminus-OFL.txt", "THIRD_PARTY_NOTICES.md"):
        assert (dest / notice).read_bytes() == Path(notice).read_bytes(), (profile, notice)
    checker = runpy.run_path(str(dest / "check_emu.py"))
    guide = (dest / "EMULATORS.md").read_text(encoding="utf-8")
    assert label.encode() in kernel and f"for **{label}** and **FW5**" in guide
    assert "Include subfolders" in guide
    assert folder in guide and checker["PROFILE"] == profile
    assert ("Atari Lynx" in guide) == (profile == "full")
    assert ("Game Gear" in guide) == (profile != "b1")
    for name, code in {**checker["CODES"], "lynxboot.img": b""}.items():
        enabled = (profile == "full" if name in ("lodjurgba.gba", "lynxboot.img")
                   else profile != "b1" if name in ("s8gba.gba", "gggba.gba", "smsgba.gba") else True)
        assert (name in guide) == enabled, (profile, name)
        assert (b"/BREEZE/EMU/" + name.encode() in kernel) == enabled
        # Build a placeholder with a valid cartridge header only, never execute it.
        data = bytearray(kernel[:196])
        data[0xac:0xb0] = code or b"TEST"
        data[0xbd] = (-sum(data[0xa0:0xbd])-25) & 255
        try:
            checker["validate"](name, data)
        except ValueError as exc:
            if enabled:
                assert not code and "512-byte Lynx BIOS" in str(exc)
            else:
                assert "unavailable" in str(exc)
        else:
            assert enabled and code
    print(label, "package, profile, guide and checker OK")
