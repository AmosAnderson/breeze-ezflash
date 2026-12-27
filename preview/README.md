# Breeze 0.6 / T6

Open Breeze-T6.gba in mGBA. This is a sample library with simulated
cartridge actions. Preferences reset when the preview restarts. The actual
kernel update and its usage guide are in release/Breeze-0.6-T6.

From the repository root with Python 3.12 and Pillow installed, run

    python preview/build.py preview
    python preview/test_ui.py
    python preview/build.py save-test
    python preview/test_save.py
    python preview/build.py nor-test
    python preview/test_nor.py
    python preview/package.py

The local dependencies in ../Air-tools are xPack ARM GCC 10.3.1-2.3,
devkitPro libgba, devkitarm-crtls and mgba_libretro.dll. The files under
build are intermediate or test programs. Only the packaged ezairkernel.bin
is for the cart. The original vendor Makefile omits Breeze artwork.
Packaging refuses to overwrite a different binary with the same version.

The emulator tests use a synthetic disk and cartridge directory. No
production games, saves or attached storage are used. The preview uses
the shared UI with in-memory settings, a sample game list and simulated
game actions. Artwork comes from theme.py, with the stock manual QR code.
The font data is a subset of ter-u12n.bdf from
https://github.com/adafruit/circuitpython/blob/main/tools/fonts/ter-u12n.bdf
with the license in ../Terminus-OFL.txt. File paths still use FatFs CP936.
