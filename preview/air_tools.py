"""Locate the local Air development kit without modifying PATH."""
import os
from pathlib import Path

base = Path(os.environ.get("BREEZE_TOOLS") or Path(__file__).resolve().parents[2] / "Air-tools").resolve()


def require(path):
    if not path.is_file():
        raise SystemExit(f"Missing {path}. Set BREEZE_TOOLS to the Air-tools directory (see preview/README.md).")
    return path


def compiler():
    candidates = sorted(base.glob("xpack-*/bin/arm-none-eabi-gcc.exe"))
    if not candidates:
        raise SystemExit(f"No ARM compiler under {base}/xpack-*/bin. Set BREEZE_TOOLS or see preview/README.md.")
    return candidates[0]
