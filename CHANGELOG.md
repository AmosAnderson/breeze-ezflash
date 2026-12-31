# Breeze changelog

These custom kernels build on the official EZ-FLASH Air 1.06
[source at `ceab997`](https://github.com/ezflash-team/ezairkernel/commit/ceab997cce40f87d99e03dd807818520c577b00a).
They require FW5 already installed. None includes an FPGA update or performs
the vendor's FW5 migration.

This log includes local builds as well as [published releases](https://github.com/AmosAnderson/breeze-ezflash/releases).
For the current version, see the [user guide](USER_GUIDE.md),
[T15.6 upgrade instructions](USER_GUIDE.md#upgrading-from-t156) and
[test guide](preview/README.md).

## [0.15.7 / T15.7](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.15.7)

- Defer Save Manager and separate installation names for reconsideration.
  Restore **Start > Restore save**, the three automatic generations and
  the first physical game's **Load save to FRAM** and **Back up FRAM** actions.
- Require a second confirmation for blank SD-to-FRAM loads. Block direct
  transfers when the save size is unknown and hide actions for no-save games.
- Allow a FRAM backup to create the live file without moving a surviving
  slot 2 or 3. Keep the restore requirement for normal launches.
- Keep NOR read diagnostics, installation checksums and report export.
  Existing T15.6 snapshots and safety copies remain on SD. Preserve the
  entire `SAVER` folder before switching builds.
- Add the illustrated [user guide](USER_GUIDE.md) and refresh the setup,
  recovery and build references. The release ZIP includes the guide.
  The published T15.6 kernel and downloads are unchanged.

## [0.15.6 / T15.6](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.15.6)

Includes the [T14 NOR diagnostics](#0140--t140) and the save tools below.

- Add read-only save health and Mode B comparisons with guided transfers.
- Keep five named manual slots per game alongside three rotating backups.
- Import raw saves, export individual files or all live saves, and verify
  displaced data in Safety before manual replacements.
- Install under a separate title and optionally copy compatible progress.
- Browse recovery files without a NOR installation and export scan reports.
- Validate on synthetic FAT16 storage and mGBA. Physical FW5 tests remain pending.

## 0.14.0 / T14.0

First distributed in the T15.6 release.

- Add read-only NOR checks for one game or the full library, a physical
  page map and optional text reports with separate first and retry results.
- Record per-page CRC32 values for new native and emulated installs.
  Compare clean GBA installs against a selected SD file. Older installs
  can still be checked for inconsistent reads.
- Keep the original FW5 directory layout and append a checksum trailer to
  both catalog copies. Use a surviving valid trailer after a partial write.
  Fall back to read consistency when valid references disagree.
- Keep the recovery header probe and scanner in internal RAM. Check the
  keypad during reads and checksumming so short B presses can cancel a scan.
- Remember the last NOR title on launch to avoid SD writes during checks.
  Physical FW5 validation is pending.

## [0.13.6 / T13.6](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.13.6)

- Use external PocketNES, Jagoomba Color, S8GBA and LodjurGBA cartridge
  files. Game Gear and Master System share S8GBA. Keep all three kernel
  packages free of emulators, games and BIOS data.
- Document public downloads and identify reference files by SHA-256 in
  the checker. Compatible self-builds work without a specific hash.
- Respect the no-save mode on previously installed emulated games during
  launch, restore and Mode B save handling.
- Verified the public cartridge files with the loader in mGBA. Physical
  FW5 testing is pending.

### Packaging since T13.3

- Added [third-party notices](THIRD_PARTY_NOTICES.md) and marked files
  modified from Air 1.06. Package builds now include the notices alongside
  the Apache and Terminus licenses. The profile tests check all three files.
- The original T13.3 GitHub downloads predate the notices. Adding the
  notices alone did not change the T13.3 kernel.

## Release history

The dates below record when GitHub published each prerelease in UTC.
Dates in the development notes refer to builds and may be earlier.
The historical entries describe the requirements at the time. Use the
[current card layout](EMULATORS.md#card-layout) for new installations.

| Published (UTC) | GitHub prerelease | Main changes |
| --- | --- | --- |
| 2026-12-29 | [T13.3](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.13.3) | Optional subfolder search and the dedicated Sega loaders from T13.2 |
| 2026-12-29 | [T13.1](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.13.1) | Search, NOR ordering, startup options and flash diagnostics |
| 2026-12-28 | [T11](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.11) | Save migration, catalog repair, add-on checks and large folders |
| 2026-12-27 | [T9](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.9) | External emulator loading for all supported systems |
| 2026-12-27 | [T7](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.7) | T6.2 interface with the T6.1 review fixes |
| 2026-12-27 | [T6.2](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.6.2) | Consistent accent colors across tabs and menus |

The cumulative T6 entry covers T1 through T6. **T1 was withdrawn. Do not
flash it.** T2 fixed the NOR directory overrun. T6.2 and T7 downloads
contain embedded emulators. T8 tested external loading before T9 made
it the default. See the [historical component notes](THIRD_PARTY_NOTICES.md#emulator-and-firmware-history)
when working with archived builds.

## Breeze 0.13.3 / T13.3 (prerelease, hardware check pending)

### Search

- On SD, **Include subfolders** searches the current folder and its
  descendants. It starts off, stays set during the session and resets on
  restart. Existing visibility rules, title and initial searches, system
  filters and installed status apply at every level.
- Show folder and match counts while scanning. **B** cancels. Recursive
  results show the selected folder, **Select** opens the complete path
  and **Partial** flags skipped entries. Press **A** to locate a game and
  **B** immediately to return to the selected result.
- Keep two batches of 90 full paths in RAM. Search creates no card index.
  Existing single-folder and NOR searches remain available.

### Upgrade and verification

- From T13.2, replace only `ezairkernel.bin`. The preference format, NOR
  layout and emulator selection are unchanged. Back up the card first.
- Desktop tests cover nested folders, duplicate names, filters, cancellation,
  cache misses, path limits, locating a match after file 512 and return to
  results. Physical timing and exFAT depth handling still need testing.

## Breeze 0.13.2 / T13.2 (local test build, hardware check pending)

- Prefer `gggba.gba` for Game Gear and `smsgba.gba` for Master System.
  Fall back to `s8gba.gba` only when the requested file is missing.
- Check each file's game code before installing to NOR. Keep the existing
  game record, save filenames and previously installed NOR games intact.
- Test dedicated, swapped, malformed and legacy emulator files in mGBA.

## Breeze 0.13.1 / T13.1 (prerelease, hardware check pending)

- Locate NOR hits by physical slot. Check the original SD directory when
  reopening a search result, including after a directory failure.
- Revert failed preference edits in memory. Read both older layouts and
  record a secondary name identifier and ROM page for new manual orders.
- Scroll long results and show the complete name with Select. Allow B to
  cancel scans, display progress and cache two batches with directory
  positions for faster paging.
- Exercise duplicate names, folder failure, write rejection, forced order
  identifier ties, a writable FAT fixture and 1,550-result paging in mGBA.

## Breeze 0.13 / T13 (local test build, hardware check pending)

- Search the current SD folder across all parts or search NOR. Filter by
  system, installed status on SD, partial title or first letter or digit.
- Sort the NOR view by catalog, title, recent play, size, favorites or
  saved manual order. Moving a row leaves the physical Mode B slot intact.
- Choose a startup screen. Keep the last selection as the default.
- Read T12 preferences and save new settings in versioned records.

## Breeze 0.12 / T12 (local test build, hardware check pending)

- Poll the last programmed word for completion and confirm the full word
  on fresh reads. Keep a finite wait, check for write-buffer aborts and
  retain full block verification and catalog readback.
- Keep install progress visible on failure. Report the affected area,
  operation, NOR byte offset and expected and observed values. Distinguish
  a failed native game block read from a cartridge write failure.
- Add scripted flash status transitions and a check for a wrong final word
  when reusing an allocation. The physical cartridge still needs testing.

## Breeze 0.11 / T11

- Publish verified saves before rotating backups. Keep interrupted files,
  protect FAT aliases, confirm ambiguous legacy ownership, verify SRAM
  banks and check restore sizes against the game.
- Validate both NOR directory copies and synchronize legacy Mode B
  settings on repair. Refuse ambiguous extents, allocate even page pairs,
  clear all padding and allow an interrupted erase to be retried.
- Keep native startup stack values, verify the IRQ table row against the
  actual game and clear the BIOS boot selector on a shortcut reset.
- Revert rejected settings, calculate the weekday automatically and page
  through large SD folders. Show complete names at confirmation and
  disable unavailable favorite and restore actions.
- Match setup instructions and the file checker to each kernel profile.
  Document LodjurGBA B3 saving, legacy migration and recovery.
- Complete old-kernel backups and copy all of SAVER before upgrading.
  Tests use mGBA and simulated storage. Physical FW5 testing is pending.

## Breeze 0.10 / T10 (local test build)

- Check save sizes before loading, separate emulator save names, offer a
  legacy copy and allow confirmed restores of blank backups.
- Bound flash polling, verify metadata and stop on write failure. Add
  mirrored NOR directories, recovery and first-slot Mode B updates.
- Process IRQ sites across blocks, check patch placement and separate
  reset and cheat controls. Holding the cheat shortcut toggles once.
- Keep the SD selection on failed installs and sample L at launch.

## Breeze 0.9 / T9

- Enabled all four [external emulators](EMULATORS.md) by default.
- Replaced binary allowlists with GBA entry, boot field, fixed byte, game
  code, header checksum, size and alignment checks. Added a Python checker.
- Kept exact matching for two legacy PocketNES RTC patches and the Lynx BIOS.
- Allowed append records to span blocks and limited the final image to
  32 MiB. Retained write verification and failure cleanup.

## Breeze T8 / Lynx B2 (local experiment)

- Accept LodjurGBA B2 with animated startup text and retain B1 support.
- Keep B2 packages separate from the original Lynx test build.

## Breeze T8 / Lynx (local experiment)

- Added single-bank LNX v1 installs with separate LodjurGBA B1 and Lynx BIOS files.
- Check the emulator, BIOS and cartridge layout before reserving NOR space.
- Retained S8 and B1 support. Lynx EEPROM saves remain unsupported.

## Breeze T8 / S8 (local experiment)

- Added Game Gear and Master System to the optional [S8 profile](EMULATORS.md).
  Both systems use the separate breeze-s8gba B1 build.
- Retained the platform extension in Sega save names to prevent collisions.
- Passed 28 Sega loader cases plus 41 existing loader cases in mGBA.
  Hardware tests are pending. T8 and T8 / B1 package hashes are unchanged.

## Breeze 0.8 / T8 (unreleased)

**Experimental build for Air FW5.** Physical testing and compatibility
with older emulator saves and save states are pending.

- Load PocketNES and Jagoomba Color from `/BREEZE/EMU/` during installation.
  Removed both embedded emulator headers from the current source tree.
  Native GBA games and previous NOR installs require no extra files.
- Support Air's PocketNES 2013 and Jagoomba Color v0.5 builds, plus the
  full PocketNES 2020 cartridge build. Handle the larger emulator across
  two 128 KiB blocks and apply the matching RTC adjustment in RAM.
- Check emulator size and CRC32 before erasing NOR. Show the expected
  SD path if the emulator is missing or fails validation.
- Build the preview and kernel under `build/` to preserve T7 artifacts.
  Exclude historical preview and release binaries from new Git archives.
- Passed 21 simulated loader cases including the optional 2013 build,
  two synthetic NES color checks and the existing UI, accent, artwork,
  save, NOR and cheat tests.

See the [migration and troubleshooting guide](EMULATORS.md) and
[loader implementation and tests](preview/README.md#external-emulator-loader).

## Breeze 0.7 / T7 — 27 December 2026

[Changes since T6.2](https://github.com/AmosAnderson/breeze-ezflash/compare/8f9ddbbe7e459bc94cd0e1168499b18820b1f1f5...88bb21e35c0a4b41ea5b3c0ac0c360aa28af6048) · [Release and test plan](release/Breeze-0.7-T7/RELEASE.md) · [Installation](release/Breeze-0.7-T7/INSTALL.txt)

**Cartridge testing is pending.** T7 combines the T6.2 interface with the
T6.1 review fixes. The following changes first shipped together in T7.

### Saves and card writes

- Preserve an interrupted first save under `/SAVER/Breeze/Interrupted/` so the next backup can proceed.
- Number repeated interruptions to avoid overwriting earlier recovery files.
- Remove a known partial blank file after a failed creation to free card space.
- Reject invalid pending save names while accepting valid multibyte CP936 characters.
- Report failures writing the second FAT copy.
- Create `/SAVER` when setting a manual save type on a fresh card.
- Check both the write and close results for per-game `.mde` files.

### NOR installation and cheats

- Plan the complete image before reserving NOR or changing the game's entry point.
- Check the last ROM page for short reads and calculate whether an extra 128 KiB page is needed.
- Enforce the 32 MiB patch limit and 8 KiB handler budget. Show “Add-on won't fit” when a clean install is needed.
- Bound patch writes to the current page and handle NES markers located on an earlier page.
- Skip the unused launch-table check during installation of fragmented files.
- Read LF and CRLF cheat files without dropping the last digit.
- Check cheat group boundaries, file reads and selection sizes. Reject malformed or empty selections with an explanation.
- Limit the combined selection to 960 byte writes, leaving space for the handler.

### Library, settings and testing

- Prevent a missing favorite folder from redirecting to a same-named file at the card root.
- Preserve Mode B when saving unrelated settings.
- Limit days to the selected month and adjust the day when changing month or leap year.
- Combined the review tests with all three accent checks. mGBA passed 59 save and mode-file checks, 45 cheat checks, 12 NOR directory cases plus patch placement checks, and 17 artwork and preference cases.
- Captured 16 UI screens and compared ten screens per accent. Verified the packaged splash and expected missing-card error in mGBA.
- Published the T7 preview, ZIP, checksum and rollback instructions. Updated the Windows checksum command in `88bb21e`.

## Breeze 0.6.2 / T6.2 — 26 December 2026

[Changes since T6.1](https://github.com/AmosAnderson/breeze-ezflash/compare/2c4721bcee82d3cb69e4e986482c9914c6537dc2...8f9ddbbe7e459bc94cd0e1168499b18820b1f1f5) · [Accent guide](release/Breeze-0.6.2-T6.2/INSTALL.txt)

- Applied the saved Lagoon, Mint or Sunrise accent to the wind symbol and active tab on SD, NOR, Setup and Help.
- Extended the accent to Setup labels, checkboxes and clock focus.
- Updated navigation hints and game action highlights to follow the same choice.
- Kept Lagoon during early startup. Preserved warning, favorite, installed-game and artwork colors.
- Added pixel comparisons for ten screens per accent and checks for saved and invalid preferences.
- Archived the verified ZIP on 27 December in `8f9ddbb`. Save and NOR behavior stayed at T6.1.

## Breeze T6.1 REVIEW — 26 December 2026

[Candidate changes from T6.1](https://github.com/AmosAnderson/breeze-ezflash/compare/2c4721bcee82d3cb69e4e986482c9914c6537dc2...39b91fd0176ce0ac6ae26d25f636bf77fab59593) · [Review findings](release/Breeze-0.6.1-T6.1/REVIEW.md)

This development build branched from T6.1. Its fixes went into T7 and
were absent from the T6.1 and T6.2 cartridge packages.

- Added interrupted-save recovery, filename validation, partial-file cleanup and mirrored FAT error reporting.
- Fixed manual save-type creation and write checks.
- Reworked patch placement, page bounds, NES marker handling and the fragmented-file installation check.
- Replaced the cheat reader and selector with bounded parsing and a combined code limit.
- Fixed missing favorite paths, Mode B persistence and calendar validation.
- Added cheat fixtures and extended save, NOR, clock and Mode B tests.
- Audited 1,460 local cheat files. Of 77,326 individual options, 77,209 decoded and 117 were rejected. This measured parsing only.

## Breeze 0.6.1 / T6.1 — 26 December 2026

[Changes since T6](https://github.com/AmosAnderson/breeze-ezflash/compare/c0c18b471df230f081801b70660d5793a4e7704d...2c4721bcee82d3cb69e4e986482c9914c6537dc2) · [Code review](release/Breeze-0.6.1-T6.1/REVIEW.md)

- Tied Mode B FRAM commands to the physical NOR page in both the menu and the transfer operation. Deleting the first game could previously expose its commands on the next visible entry.
- Cleared the previous game's cheat selection when opening SD actions.
- Required all four GBA ID bytes before installation and gave artwork lookup its own ID buffer.
- Restored support for the Air pack's top-down BMPs and corrected row order for bottom-up images.
- Validated image headers, retained Air colors and handled mixed-case IDs and the dot directory used by `1.42`.
- Stopped the third browser row from painting over the artwork during idle redraw.
- Added checks for missing, truncated and malformed art, switching games and pixel accuracy after redraw.
- Added a NOR fixture with the first physical page free. The release passed 17 artwork cases, 12 NOR cases and 29 save checks.

## Breeze 0.6 / T6 — 26 December 2026

[Official Air 1.06 through T6](https://github.com/AmosAnderson/breeze-ezflash/compare/ceab997cce40f87d99e03dd807818520c577b00a...c0c18b471df230f081801b70660d5793a4e7704d) · [Controls and installation](release/Breeze-0.6-T6/INSTALL.txt)

This cumulative entry covers T1 through T6, starting from the official
Air 1.06 kernel. Later entries describe changes since the preceding release.

**Do not flash T1.** A NOR directory buffer overrun was confirmed and a
freeze was reported. [T2](release/Air-EN-1.06-T2/INSTALL.txt) fixed the overrun.

### English interface and kernel compatibility

- Switched the interface to English and removed the language chooser.
- Replaced the original fonts with the Terminus 6×12 Latin subset.
- Tightened memory and browser list bounds.
- Removed the FPGA updater from the custom kernel.
- Preserved CP936 filesystem paths, mapped supported accented characters and clipped text at screen edges.
- Reserved the stock language settings word and used the English cheat directory.
- Moved the 6,000-byte cheat line buffer to internal RAM.

### Browser and interface

- Unified SD, NOR, Setup and Help under a tabbed interface with a clock, game actions and on-screen controls.
- Added D-pad paging, file sizes, position counts and empty-folder messages.
- Added Original, No extension and Short titles display modes. Short titles hide common regions and revisions without renaming files.
- Added Relaxed, Normal and Fast key repeat plus Lagoon, Mint and Sunrise accents.
- Made Select toggle the existing `/IMGS` artwork panel and remember the choice.
- Displayed “Limit” when a directory exceeds 256 folders or 512 files, or names reach 100 bytes.
- Hid Breeze's internal settings and save-history folders from the browser.
- Added messages for unreadable folders, directory errors and unsupported files.
- Added confirmation for deleting the selected SD file with L + Start.

### Library and preferences

- Added the Start menu with Favorites, Recently played, Restore save, NOR storage, Breeze settings and About Breeze.
- Stored up to eight favorites, distinguishing SD paths from NOR entries.
- Offered to remove missing favorites and reported uninstalled recent games.
- Remembered ten recent NOR launches and the last opened game.
- Alternated checksummed preferences between `/BREEZE/A.DAT` and `/BREEZE/B.DAT` and reported failed writes.
- Marked same-named NOR entries and offered to jump to them from SD. This compares filenames only.

### Saves and storage

- Kept live `.sav` and `.esv` files in `/SAVER` and staged replacements in `/SAVER/Breeze/New`.
- Reopened and compared staged data before replacing a live save. Stopped suspect blank overwrites.
- Rotated only changed data through three backup slots, newest first.
- Added a restore picker with slot sizes and confirmation. Restoring moves the current save to slot 1 for recovery and takes effect on the next Mode A launch.
- Kept failed backups pending, offered retry and required explicit confirmation to discard progress.
- Checked the length and value of manual save-type files when reading them.
- Reset SD retries for each read batch and disabled SD access on failed transfers.

### NOR management

- Fixed the T1 NOR directory buffer overrun by bounding the directory read.
- Listed the FW5 directory without bank switching or flash writes.
- Rejected invalid entries, overlapping allocations and directory/map mismatches. Distinguished an empty list from a read error.
- Protected critical flash operations from interrupts.
- Kept new allocations in memory until game data was sent.
- Left the directory unchanged when formatting was canceled.
- Checked ROM sizes and read lengths and padded partial blocks with `0xFF`.
- Compacted the NOR directory after deletion and cleared the unused final entry.

- Displayed used capacity, game count, free space and the largest contiguous gap.
- Added installation progress and optional 128 KiB block readback. Reported verification failures.
- Added confirmation prompts for removing a NOR game and for transferring saves in either direction between FRAM and SD.
- Required a second confirmation with Select + Start to format NOR.

### Development tools and testing

- Added the English mGBA preview, simulated settings, Python build and packaging tools, and Terminus license.
- Added 11 synthetic mGBA directory and allocation tests. Preserved the FW5-tested T2 package in `0318b05`.
- Added a simulated Breeze library, generated interface artwork and mGBA browser tests.
- Added 29 save checks on simulated FAT16 storage and matching and mismatching readback tests alongside 11 NOR directory cases.
