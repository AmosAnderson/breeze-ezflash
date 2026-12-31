# Building and testing Breeze 0.15.7 / T15.7

[T15.7](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.15.7) is a release for Air FW5. See the [user guide](../USER_GUIDE.md)
for installation and rollback. The desktop tests exercise simulated storage.
Hardware validation is pending.

## Build and run the standard tests

Run from the kernel repository root in Windows PowerShell. Use Python
3.12 with Pillow and assertions enabled. The build uses Git to verify
inputs and invokes the repository's `Link_kernel_image.exe` for packaging.
The original vendor Makefile omits Breeze artwork.

Place the local toolchain beside the checkout or set
`$env:BREEZE_TOOLS` to the full path of your Air-tools directory.
The build uses the first matching compiler in sorted `xpack-*` order. The tested layout is

```text
parent/
  Air-tools/
    xpack-arm-none-eabi-gcc-10.3.1-2.3/bin/arm-none-eabi-gcc.exe
    libgba/include/
    libgba/src/
    devkitarm-crtls/gba_crt0.s
    devkitarm-crtls/gba_cart.ld
    mgba_libretro.dll
  breeze-ezflash/
    source/
    preview/
    image.bin
    Link_kernel_image.exe
```

### Preview and browser

```powershell
python preview/build.py preview
python preview/test_ui.py
python preview/test_accents.py
python preview/build.py art-test
python preview/test_art.py
```

Open `build/Breeze-T15.7.gba` in mGBA for a flat sample library with
in-memory settings and simulated game actions. Select toggles sample
artwork. The nested-folder tests need both the preview and the separate
`art-test` build. They use a synthetic FAT16 volume and the production
browser. The WRIT fixture overlays writes in RAM for settings readback.
No attached storage or production saves are used.

### Saves, NOR and native add-ons

```powershell
python preview/build.py save-test
python preview/test_save.py
python preview/build.py nor-test
python preview/test_nor.py
python preview/test_cheat.py
python preview/test_addon.py
```

For the separate loader suite, follow [emulator tests](#tests) below.
Run one build at a time. Profiles share intermediate objects, the build
log and test ROM filenames.

### Package and check all profiles

```powershell
python preview/package.py --b1
python preview/package.py --s8
python preview/package.py
python preview/test_profiles.py
```

| Profile | Emulated systems | Package directory |
| --- | --- | --- |
| `--b1` | NES, GB and GBC | `build/Breeze-T15.7-B1/` |
| `--s8` | B1 plus Game Gear and Master System | `build/Breeze-T15.7-S8/` |
| Default or `--lynx` | S8 plus Atari Lynx | `build/Breeze-0.15.7-T15.7/` |

All profiles support native GBA. Copy only `ezairkernel.bin` to the card
root for a kernel update. Supply emulator files separately in `/BREEZE/EMU/`.
Packaging creates local directories and refuses to overwrite a different
kernel with the same version or include unexpected files.

## Search implementation and regression coverage

[The browser](../source/breeze.c) keeps the checkbox in session memory.
Ordinary SD searches scan the current directory. NOR hits carry physical
slot numbers. Recursive SD searches start at `currentpath` and keep an
explicit stack of FatFs directory cursors. Each child consumes part of the
255-byte path budget. The walk does not grow the C call stack with depth.

- `visibleEntry` shares browser visibility rules with the recursive walk.
  The initial pass counts matches and retains two batches of 90 full
  paths. Each result page contains six rows. A forward cache miss can
  continue the walk. Backward misses can require a fresh walk.
- The lower 64 KiB of `pReadCache` holds paths and selection metadata.
  The upper half holds traversal state during search and can be reused
  for artwork after closing the walk. Other browser actions clear the
  immediate **B** return shortcut before reusing that memory.
- `walkHit` checks B directly between directory reads. Calling libgba
  `scanKeys()` on every entry would advance key repeat independently of
  display frames. Keep the single-tap paging test when editing this code.

[test_art.py](test_art.py) covers session reset, sibling exclusion, hidden
and system directories, filters, identical names, full paths, cancellation,
return after Locate, 440 recursive matches, skipped paths and a match after
file 512. The flat browser cases cover 1,550 matches, long names and folder
paging. The settings cases cover legacy reads, failed writes, colliding
primary order IDs, readback and reload. NOR tests check that sorting and
moving a row preserve the selected game.

## Save regression coverage

The T15.7 save fixture passes 357 checks using FatFs, a synthetic FAT16
card and simulated cartridge banks. It covers normal backup, interrupted
writes, pending markers, three generations of history and restore.
Manual transfer tests check blank-load cancellation before any bank
command or write, unknown modes, both banks, and backup with only an older
slot remaining. The profile test checks for the restore and FRAM actions in each kernel
and rejects the removed Save Manager menus.

For an Air FW5 hardware pass, back up the complete card and use disposable
saves. Compare computer checksums for 512 B, 8 KiB, 32 KiB, 64 KiB and
128 KiB saves. Check both banks, FRAM eligibility after sorting, cancellation,
power cycles after successful writes, full-card refusal, and recovery
after removing a test game. Verify that original files and unrelated
slots are unchanged. Avoid interrupting writes on a card with real progress.

## UI and graphics

The UI checks exercise failed writes to all three settings rows, a later
unrelated save, leap days and year rollover. The artwork fixture also
navigates past file 512 and folder 256, returns to the last selected part
and checks long favorite paths with matching prefixes. Native add-on tests
use synthetic ROM data to check stack initialization, IRQ row selection
and the reset shortcut with both initial BIOS boot selector values.

The accent test compares all pixels across ten screens in each theme.
It also captures build/Accents-T15.7.png from mGBA. The columns show Lagoon,
Mint and Sunrise from left to right. The header strips and paired
highlight colors come from theme.py. The splash appears before settings
load from the SD card and keeps the original Lagoon colors.

The artwork fixture checks the production loader on a synthetic card.
It compares every displayed artwork pixel, including after
idle redraws and changing the selection. It checks saved accents and
fallback for an invalid theme. Pass an optional local artwork
audit directory to test_art.py to verify its manifest and render samples
in memory. No user artwork is embedded in the kernel or preview.
UI graphics come from theme.py with the stock manual QR code.
The font data is a subset of ter-u12n.bdf from
[CircuitPython](https://github.com/adafruit/circuitpython/blob/main/tools/fonts/ter-u12n.bdf)
with the license in ../Terminus-OFL.txt. File paths still use FatFs CP936.

## External emulator loader

The [T15.7 guide](../EMULATORS.md) covers the filenames, GBA header contract,
byte layouts, game limits, save paths and legacy PocketNES RTC behavior.
Game Gear and Master System share s8gba.gba. The game extension
selects the mode flag. The checker identifies known public binaries by
SHA-256 for convenience. The kernel accepts compatible self-builds.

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

T15.7 uses the same two 128 KiB sectors. The directory at 0x7A0000 and
960-byte map at 0x7E0000 keep their FW5 offsets. The map now precedes a
second directory. The existing directory CRC32 and format marker precede
the optional checksum trailer. The verified mirror is committed first, followed by any
first-page mode change and the primary directory. Recovery prefers the
committed mirror. Deletion and format commit removal before erasing data.
Legacy directories are read without conversion until a catalog write.
Inspection compares both directory bodies. Repair preserves an intact
copy while rebuilding its peer. Unexpected legacy allocations block
repair. A stale Mode B setting by itself requires only a settings write.

Only the `nor-test` build defines `BREEZE_NOR_TEST` for the NOR test hooks.
The NOR suite tests interrupted writes, CRC failures, stale Mode B settings,
map reconstruction, invalid headers and rejection of inconsistent records.
For **Check reads**, the fixture tracks bank switches, injects differences
between passes and checks cancellation, address bounds and interrupt state.
The browser suite scans the second of two similarly named entries and
checks for SD writes. The linker symbol check guards against the compiler
inlining the page reader or recovery header probe into ROM. The desktop
preview simulates progress. The production browser fixture tests six short
B presses at different offsets during scanning.
The optional BZR1 trailer in each sealed catalog contains the directory
CRC32, 960 page CRC32 values, 120 bytes of validity bits, a trailer CRC32
and the magic word. Each copy must match the authoritative directory.
One valid copy suffices. Two conflicting valid copies disable verification.
Tests cover interrupted writes in either trailer, mixed retry failures, stale bindings,
missing pages, damaged or torn records, deletion, CRC failures on stable
reads, clean SD comparison and verified report export. On FW5, test a
power cycle after both native and emulator installs, compare with the same
SD source, remove and reuse a gap, then inspect a library report.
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

For reproducible tests, use the [public files](../EMULATORS.md#building-or-sourcing-an-emulator)
in a local folder with the card filenames. The tests assume the reference
file sizes and PocketNES startup timing. The full
suite uses all four emulators and supplies a synthetic Lynx BIOS.
Use `--loader-only` to skip the two PocketNES playback tests when using
synthetic emulator fixtures. The loader tests compare every captured page
checksum against the independently built image.

```powershell
$emu = "../SD-CARD/BREEZE/EMU"
python preview/build.py emu-test
python preview/test_emu.py --lynx $emu
python preview/build.py emu-test --s8
python preview/test_emu.py --s8 $emu
python preview/build.py emu-test --b1
python preview/test_emu.py $emu
```

For legacy RTC coverage, run the B1 test with a directory containing
a 2020 PocketNES build and Jagoomba Color, followed by the optional
2013 PocketNES file. Replace the example path with your local copy.

```powershell
python preview/test_emu.py $emu "../reference/pocketnes-2013.gba"
```

[test_emu.py](test_emu.py) makes a read-only FAT16 fixture, constructs an
independent expected image and checks [check_emu.py](check_emu.py) against
the production loader. [emu_test.c](emu_test.c) simulates reads and NOR
operations in mGBA. The Lynx fixture substitutes a synthetic 512-byte pattern
with CRC32 `1C613576` only for the test executable. Hardware requires the
real BIOS checksum. Never put a test executable on the card.

Tests cover code and checksum mismatches, boot field and entry errors,
modified headers, RTC patch selection, block and allocation boundaries,
the 256 KiB limit, image overflow, BIOS errors, a changed tail, insufficient
space and failed verification. Test harnesses compare programmed bytes
including padding and check that failed installs leave no new directory
entry. Two NROM programs check screen colors. Synthetic changes to binary
length test placement only. They do not prove those variants will run.

On FW5 hardware, use backed-up saves and unique game names. Test launching,
input, audio, clock behavior, saves after power cycling and switching
between already installed and newly installed games. These checks remain
separate from desktop tests.

## Hardware checklist

1. On a backed-up FW5 card, confirm the version in Help. Check that
   **Include subfolders** starts off, survives reopening search and resets
   on reboot. Try FAT32 and exFAT, including a deep folder and a large set.
2. Search from a parent and from a child. Check paths for duplicate names,
   cancel a scan and return with **B** after locating a result with art.
   Record timing, skipped entries and the filesystem for each run.
3. Use disposable games and saves to test install, verification, launch,
   save backup, reload, deletion and gap reuse. Check Mode B ownership
   after changing the display order. Verify native reset and cheat controls.
4. Install one game for each Sega system using the same S8GBA file.
   Check timing, sound, controls and battery saves on the cartridge.

## Packaging

[package.py](package.py) verifies the selected profile, checks for known
embedded emulator strings, rebuilds the kernel and checks the linker output.
Local builds include `ezairkernel.bin`, `SHA256.txt`, `EMULATORS.md`,
`USER_GUIDE.md`, the guide screenshots, `check_emu.py`
and copies of `LICENSE`, `Terminus-OFL.txt` and
[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md). Update the source
links in the notices if the toolchain changes. The profile test checks
guides, checkers, notices, checksums and kernel labels for all three builds. Put only `ezairkernel.bin` at the card root.

The published T15.6 ZIP predates the illustrated manual. The T15.7 ZIP
includes the manual as it stood at release. The repository guide can receive
corrections between releases. The packager copies the shared guide and
flattens its image paths to `Guide-*.png` for offline viewing. Keep the files
together. Verify local and reduced builds against their own `SHA256.txt`.

After rebuilding the three profiles, open each packaged `USER_GUIDE.md`
and check its links to `EMULATORS.md`. Shared links must point to sections
retained in all three profiles. Check the [published hashes](../USER_GUIDE.md#check-the-download)
against the original assets. A ZIP rebuilt with updated documentation will
have a different hash even if the kernel is unchanged.

To refresh screenshots, build and run the preview and art suites above.
Inspect the PNGs in `build/` before copying matching files into
`docs/screens/`. Check that the guide and README still describe the actual
menus. Keep screenshots of simulated data clearly labeled.

Keep emulator and BIOS files out of kernel packages. The
[export rules](../.gitattributes) exclude historical preview and release
binaries from new Git archives. Earlier releases and repository history
can still contain copies.


When changing versions, update `source/breeze.h`, preview headers and
artwork labels, build paths, package checks, profile tests and the guides
together. The reduced guides are derived from `EMULATORS.md` by section
heading and table row. Preserve the delimiters used by `package.py` or
update its filters. Run all three package builds and `test_profiles.py`
after documentation changes.
