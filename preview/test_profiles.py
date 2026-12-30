"""Check the guide and checker alongside each of the three packaged kernels."""
from hashlib import sha256
from pathlib import Path
import runpy

for folder, label, profile in [
        ("Breeze-0.15.6-T15.6", "Breeze 0.15.6 / T15.6", "full"),
        ("Breeze-T15.6-S8", "Breeze T15.6 / S8", "s8"),
        ("Breeze-T15.6-B1", "Breeze T15.6 / B1", "b1")]:
    dest = Path("build") / folder
    kernel = (dest / "ezairkernel.bin").read_bytes()
    assert sha256(kernel).hexdigest() == (dest / "SHA256.txt").read_text().split()[0]
    for notice in ("LICENSE", "Terminus-OFL.txt", "THIRD_PARTY_NOTICES.md"):
        assert (dest / notice).read_bytes() == Path(notice).read_bytes(), (profile, notice)
    assert not list(dest.rglob("*.gba")) and not list(dest.rglob("*.img"))
    checker = runpy.run_path(str(dest / "check_emu.py"))
    guide = (dest / "EMULATORS.md").read_text(encoding="utf-8")
    assert label.encode() in kernel and f"for **{label}** and **FW5**" in guide
    assert "Include subfolders" in guide
    assert "### Save Manager" in guide and "Named slots" in guide
    for feature in (b"SAVE MANAGER", b"MODE B SAVES", b"RECOVERY SCAN", b"Install with new name"):
        assert feature in kernel, (profile, feature)
    assert folder in guide and checker["PROFILE"] == profile
    assert ("Atari Lynx" in guide) == (profile == "full")
    assert ("Game Gear" in guide) == (profile != "b1")
    assert set(checker["CODES"]) == {"pocketnes.gba", "jagoombacolor.gba", "lodjurgba.gba", "s8gba.gba"}
    for name, code in {**checker["CODES"], "lynxboot.img": b""}.items():
        enabled = (profile == "full" if name in ("lodjurgba.gba", "lynxboot.img")
                   else profile != "b1" if name == "s8gba.gba" else True)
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
