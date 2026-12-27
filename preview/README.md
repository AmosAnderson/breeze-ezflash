# Breeze T6.1 REVIEW

This branch contains experimental changes found during the T6 review.
The known T6.1 release is preserved in release/Breeze-0.6.1-T6.1. The
review build is separate. Its intermediate outputs stay under build.
The review preview must be rebuilt locally before using it.

Open build/Breeze-Review.gba in mGBA. This is a sample library with simulated
cartridge actions. Preferences reset when the preview restarts. The actual
kernel update and its usage guide are in release/Breeze-0.6.1-T6.1.

From the repository root with Python 3.12 and Pillow installed, run

    python preview/build.py preview
    python preview/test_ui.py
    python preview/build.py art-test
    python preview/test_art.py
    python preview/build.py save-test
    python preview/test_save.py
    python preview/build.py nor-test
    python preview/test_nor.py
    python preview/test_cheat.py
    python preview/build.py

The local dependencies in ../Air-tools are xPack ARM GCC 10.3.1-2.3,
devkitPro libgba, devkitarm-crtls and mgba_libretro.dll. The files under
build are intermediate or test programs. Only the packaged ezairkernel.bin
is for the cart. The original vendor Makefile omits Breeze artwork.
Packaging refuses to overwrite a different binary with the same version.

The emulator tests use a synthetic disk and cartridge directory. No
production games, saves or attached storage are used. The preview uses
the shared UI with in-memory settings, a sample game list and simulated
game actions. Select shows a sample image based on the Breeze splash.
The separate art-test uses the production loader, browser and FatFs on a
read-only test card. It compares every displayed pixel, including after
idle redraws and changing the selection. Pass an optional local artwork
audit directory to test_art.py to verify its manifest and render samples
in memory. No user artwork is embedded in the kernel or preview.
UI graphics come from theme.py with the stock manual QR code.
The font data is a subset of ter-u12n.bdf from
https://github.com/adafruit/circuitpython/blob/main/tools/fonts/ter-u12n.bdf
with the license in ../Terminus-OFL.txt. File paths still use FatFs CP936.

## Review branch validation

The T6.1 report under release lists the issues that prompted these changes.
The emulator suite for this branch includes 59 save and mode-file checks,
45 cheat checks, RTC date clamping, reopening Mode B settings, 12 NOR
directory fixtures with add-on page tests and the T6.1 artwork checks.
A separate local pack scan read all 1,460 cheat lists and decoded 77,209
of 77,326 individual options. Use a disposable save for any later tests
on a physical card. Real flash commands and game behavior remain untested.

The review code retains a first-save orphan in /SAVER/Breeze/Interrupted,
reports secondary FAT write failures and checks pending filenames. The
add-on installer plans page coverage before programming, and returns an
error if the complete handler cannot fit. The menu limits a combined cheat
selection to 960 byte writes. Missing favorite paths no longer fall back
to same-named items in the root directory.

The branch does not address power-loss atomicity of NOR metadata, hardware
busy-loop timeouts or compatibility with nonstandard existing save lengths.
