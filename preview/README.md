# Breeze 0.7 / T7

Open Breeze-T7.gba in mGBA. This is a sample library with simulated
cartridge actions. Preferences reset when the preview restarts. Download
the packaged kernel from [GitHub Releases](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.7).
Local builds write ezairkernel.bin to release/Breeze-0.7-T7.

From the repository root with Python 3.12 and Pillow installed, run

    python preview/build.py preview
    python preview/test_ui.py
    python preview/test_accents.py
    python preview/build.py art-test
    python preview/test_art.py
    python preview/build.py save-test
    python preview/test_save.py
    python preview/build.py nor-test
    python preview/test_nor.py
    python preview/test_cheat.py
    python preview/package.py

The local dependencies in ../Air-tools are xPack ARM GCC 10.3.1-2.3,
devkitPro libgba, devkitarm-crtls and mgba_libretro.dll. The files under
build are intermediate or test programs. Only the packaged ezairkernel.bin
is for the cart. The original vendor Makefile omits Breeze artwork.
Packaging refuses to overwrite a different binary with the same version.

The emulator tests use a synthetic disk and cartridge directory. No
production games, saves or attached storage are used. The preview uses
the shared UI with in-memory settings, a sample game list and simulated
game actions. Select shows a sample image based on the Breeze splash.

The accent test compares all pixels across ten screens in each theme.
It also captures Accents-T7.png from mGBA. The columns show Lagoon,
Mint and Sunrise from left to right. The header strips and paired
highlight colors come from theme.py. The splash appears before settings
load from the SD card and keeps the original Lagoon colors.

The separate art-test uses the production loader, browser and FatFs on a
read-only test card. It compares every displayed pixel, including after
idle redraws and changing the selection. It checks saved accents and
fallback for an invalid theme. Pass an optional local artwork
audit directory to test_art.py to verify its manifest and render samples
in memory. No user artwork is embedded in the kernel or preview.
UI graphics come from theme.py with the stock manual QR code.
The font data is a subset of ter-u12n.bdf from
https://github.com/adafruit/circuitpython/blob/main/tools/fonts/ter-u12n.bdf
with the license in ../Terminus-OFL.txt. File paths still use FatFs CP936.
