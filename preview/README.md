# Breeze 0.13.2 / T13.2 local tests

T13.2 is a prerelease. Physical FW5 testing is pending.

Open build/Breeze-T13.2.gba in mGBA after building the preview. It uses a
sample library and simulated cartridge actions. Local updates go to
build/Breeze-0.13.2-T13.2. See [external emulator setup](../EMULATORS.md).

## Build and run the standard tests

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
    python preview/test_addon.py
    python preview/package.py
    python preview/package.py --s8
    python preview/package.py --b1
    python preview/test_profiles.py

The local dependencies in ../Air-tools are xPack ARM GCC 10.3.1-2.3,
devkitPro libgba, devkitarm-crtls and mgba_libretro.dll. The files under
build are intermediate or test programs. Only the packaged ezairkernel.bin
is for the cart. The original vendor Makefile omits Breeze artwork.
Packaging refuses to overwrite a different binary with the same version.

The emulator tests use a synthetic disk and cartridge directory. No
production games, saves or attached storage are used. The preview uses
the shared UI with in-memory settings, a sample game list and simulated
game actions. Select shows a sample image based on the Breeze splash.

The browser tests use both the preview and art-test builds. They cover
search across 513 files, filters, legacy preferences, startup choices,
saved NOR orders and the launch target after a manual move. T13.2 also
checks mismatched folders, duplicate NOR names, write failures, scrolling,
cancellation and 1,550 matches. The WRIT fixture uses a RAM sector overlay
for FatFs readback and simulates identical primary order IDs. Its saved
settings are loaded into a new instance to verify manual ordering.

The UI checks exercise failed writes to all three settings rows, a later
unrelated save, leap days and year rollover. The artwork fixture also
navigates past file 512 and folder 256, returns to the last selected part
and checks long favorite paths with matching prefixes. Native add-on tests
use synthetic ROM data to check stack initialization, IRQ row selection
and the reset shortcut with both initial BIOS boot selector values.

The accent test compares all pixels across ten screens in each theme.
It also captures build/Accents-T13.2.png from mGBA. The columns show Lagoon,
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

## External emulator loader

The [T13.2 guide](../EMULATORS.md) covers the filenames, GBA header contract,
byte layouts, game limits, save paths and legacy PocketNES RTC behavior.
The default build includes NES, GB, GBC, Game Gear, Master System and Lynx.
`--lynx` selects the same build. For smaller configurations, `--s8` omits
Lynx and `--b1` includes only NES, GB and GBC. All use structural checks.
Reduced packages go to `build/Breeze-T13.2-S8/` and `build/Breeze-T13.2-B1/`.
Older T8 files already on disk keep the original validation behavior.

### Installation path

[Check_file_type and LoadEMU2NOR](../source/ezkernelnew.c) select the
absolute emulator path from the game extension. Native GBA uses its own
installer. The game opens relative to the current SD folder.

1. `readEmulator` preflights up to two 128 KiB blocks using one buffer.
   It reads the optional tail first and records its CRC32, rewinds and
   reads the first block. `validEmuHeader` checks the header. Only matching
   legacy PocketNES images receive an RTC patch in that first block.
2. The loader constructs the append records separately. It validates the
   game and any required BIOS before requesting space. The 32 MiB limit
   covers all executable bytes, records, boot data and game bytes.
3. [Find_NOR_space](../source/NORflash_OP.c) reserves a contiguous run.
   Each block holds remaining executable bytes, as much of the records as
   fits and then game data. The loader rechecks any reread tail against
   the original read. It handles exact block ends and split records.
4. `programEmuBlock` erases, writes and optionally verifies each block.
   An unused final 128 KiB page is erased and optionally verified as FF.
   Only after the last block succeeds does the kernel commit the directory
   and allocation map. On failure it releases the in-memory reservation.
   Already programmed blocks may have changed.
5. [bzSaveName](../source/breeze_save.c) computes save names separately.
   The installed game keeps the emulator that was used at install time.

### Catalog recovery

T13.2 uses the same two 128 KiB sectors. The directory at 0x7A0000 and
960-byte map at 0x7E0000 keep their FW5 offsets. The map now precedes a
second directory. Each directory ends with its CRC32 and a format marker
written last. The verified mirror is committed first, followed by any
first-page mode change and the primary directory. Recovery prefers the
committed mirror. Deletion and format commit removal before erasing data.
Legacy directories are read without conversion until a catalog write.
Inspection compares both directory bodies. Repair preserves an intact
copy while rebuilding its peer. Unexpected legacy allocations block
repair. A stale Mode B setting by itself requires only a settings write.

Only the `nor-test` build defines `BREEZE_NOR_TEST` for the NOR test hooks.
The NOR suite tests interrupted writes, CRC failures, stale Mode B settings,
map reconstruction, invalid headers and rejection of inconsistent records.
The native NOR fixture substitutes flash operations in its test object
only, including interrupted format, retry and reuse of a nonblank gap.
Scripted reads exercise the same FlashReady loop with a shorter timeout.
They cover repeated busy samples, completion during a timing-limit check,
buffer abort, data mismatch and a chip that stays busy. See the
[S29WS512P status flowchart, pages 44-47](https://www.ic-golden.com/wp-content/uploads/2023/09/S29WS512P0SBFW000.pdf#page=44).
The fixture cannot reproduce the timing of the actual cartridge bus.
The save suite uses a sparse FAT16 volume and distinct simulated SRAM banks.
It fails individual renames before they begin and checks recovery on retry.
It also exercises FAT aliases, CP936 comparisons, legacy ownership, size
mismatches and failed bank writes. It cannot simulate loss of power during
an individual SD sector update.
Physical FW5 validation still needs an install, delete, gap reuse, Mode B
round trip and reset/cheat shortcut tests. Use a spare cartridge for
controlled interruption testing.

### Tests

Run with assertions enabled from the kernel checkout. Substitute folders
containing your own binaries. The `--lynx` test includes all four emulators.
The second invocation tests legacy images using a 2020 PocketNES and
Jagoomba Color folder and an optional separate 2013 PocketNES file.

```powershell
python preview/build.py emu-test
python preview/test_emu.py --lynx ../SD-CARD/BREEZE/EMU
python preview/build.py emu-test --b1
python preview/test_emu.py ../Air-tools/Breeze-SD/BREEZE/EMU ../Air-tools/T7-embedded-backup/pocketnes-2013.gba
python preview/package.py
```

Point the first test at an EMU directory with all three Sega files.
The tests need gggba.gba, smsgba.gba and s8gba.gba together to cover
preferred files, rejected swaps and fallback.

For Sega without Lynx, pass `--s8` to both the test build and test runner.
For NES and GB only, use `--b1` on the test build and omit profile flags
on the runner. Use known working input carts for the NROM screen tests.

[test_emu.py](test_emu.py) makes a read-only FAT16 fixture, constructs an
independent expected image and checks [check_emu.py](check_emu.py) against
the production loader. [emu_test.c](emu_test.c) simulates reads and NOR
operations in mGBA. The Lynx fixture substitutes a synthetic 512-byte pattern
with CRC32 `1C613576` only for the test executable. Hardware requires the
real BIOS checksum. Never put a test executable on the card.

Tests cover code and checksum mismatches, boot field and entry errors,
custom builds, RTC patch selection, both block edges, split records,
the 256 KiB limit, image overflow, BIOS errors, a changed tail, insufficient
space and failed verification. Test harnesses compare programmed bytes
including padding and check that failed installs leave no new directory
entry. Two NROM programs check screen colors. Synthetic changes to binary
length test placement only. They do not prove those variants will run.

On FW5 hardware, use backed-up saves and unique game names. Test launching,
input, audio, clock behavior, saves after power cycling and switching
between already installed and newly installed games. These checks remain
separate from desktop tests.

### Packaging

[package.py](package.py) verifies the selected profile, checks for known
embedded emulator strings, rebuilds the kernel and checks the linker output.
It includes `ezairkernel.bin`, `SHA256.txt`, `EMULATORS.md`, `check_emu.py`
and license notices. The profile test checks all three generated guides,
checkers, checksums and kernel labels together. Put only `ezairkernel.bin` at the card root.

Keep emulator and BIOS files out of kernel packages. The
[export rules](../.gitattributes) exclude historical preview and release
binaries from new Git archives. Earlier releases and repository history
can still contain copies.
