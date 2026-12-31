# Breeze for EZ-FLASH Air

*Modified by Breeze contributors from the EZ-FLASH Air 1.06 README (`ceab997`).*

**Breeze 0.15.7 / T15.7** is the current release for EZ-FLASH Air cartridges
already on **FW5**. Breeze installs games from microSD to the cartridge's
NOR flash, manages saves and lets you search your library. The kernel leaves
the FPGA unchanged. Testing on physical hardware is pending.

**[Read the complete user guide](USER_GUIDE.md)** | [Download T15.7](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.15.7) | [Build T15.7](preview/README.md#package-and-check-all-profiles)

The [published T15.6 release](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.15.6)
still includes Save Manager. T15.7 restores the earlier three-backup menu
and direct FRAM actions while retaining NOR diagnostics. Before upgrading,
[export any T15.6 snapshots you want to use](USER_GUIDE.md#upgrading-from-t156).
Save Manager and its comparison screen are absent from T15.7.

New to Breeze? [Install the kernel](USER_GUIDE.md#installation), then
[play a game and check your first save](USER_GUIDE.md#first-game).
Missing progress? Check [Mode B](USER_GUIDE.md#mode-b) and
[Restore save](USER_GUIDE.md#restore-save) before launching another game.

[Emulator setup](#emulators) | [Screenshots](#screenshots) | [Changes since stock](#what-changed-since-stock-air-106) |
[Stability fixes](#stability-and-recovery-fixes) |
[Card setup and upgrades](EMULATORS.md#installing-and-updating) |
[Save recovery](EMULATORS.md#save-migration-and-recovery) |
[Build and test](preview/README.md) |
[Changelog](CHANGELOG.md) | [Third-party notices](THIRD_PARTY_NOTICES.md) |
[Roadmap and implementation status](docs/ROADMAP.md)

## Screenshots

These T15.7 screens use sample data in mGBA. Press **Select** on SD to toggle cover art for GBA files.

| SD browser | Cover art |
| --- | --- |
| ![SD library with favorite and installed markers](docs/screens/Library.png) | ![Sample GBA artwork beside the list](docs/screens/Artwork.png) |

| Restore save | NOR read checks |
| --- | --- |
| ![Three automatic backups](docs/screens/Restore.png) | ![NOR map, page coverage and report controls](docs/screens/ReadMap.png) |

<details>
<summary>See the library menu, preferences, game installation and NOR storage</summary>

| Library menu | Breeze settings |
| --- | --- |
| ![Start menu](docs/screens/Quick.png) | ![Display, verification and startup preferences](docs/screens/Options.png) |

| Native GBA installation | NOR storage |
| --- | --- |
| ![Install clean, add-ons and save type](docs/screens/Actions.png) | ![Allocation map, free space and largest gap](docs/screens/Storage.png) |

</details>

## Find a game

On the SD tab, open a folder and choose **Start > Search / filter / A-Z**.
Search starts in that folder only. To include everything beneath it, press
**Up** from the top keyboard row, then **A** on **Include subfolders**.
Press **Start** to search. The checkbox resets to off when you restart.

| Search | Results | Full path | Located file |
| --- | --- | --- | --- |
| ![Include subfolders](docs/screens/Tree-keyboard.png) | ![Nested matches](docs/screens/Tree-results.png) | ![Full SD path](docs/screens/Tree-path.png) | ![Selected file](docs/screens/Tree-located.png) |

Start at the card root to search every visible folder. You can organize
games by system, region or any other scheme. **Select** on a result shows
the full path. **A** locates the file. Press **B** immediately afterward
to return to the same recursive results. **B** also cancels a running scan.

See [library controls](EMULATORS.md#t157-library-controls) for filters,
search limits, NOR sorting, favorites and startup options.

## Install or upgrade

1. Confirm the cartridge is an Air on FW5. Finish pending backups in the
   old kernel, then copy the whole card to a computer. Include `SAVER`,
   `BREEZE` and a known working kernel for rollback.
2. [Verify the download](USER_GUIDE.md#check-the-download) and copy `ezairkernel.bin` to the microSD root. For emulation, check
   the [required files](#emulators) before installing new games.
3. Safely eject the card. With power off, insert it and select Mode A.
   Hold **R** during power-on, confirm with **A** and keep power stable
   until the update finishes. Check Help for **Breeze 0.15.7 / T15.7**
   and **FW5**.
4. On SD, select an extracted game and press **A** to install it. Leave
   **Verify writes** enabled. Press **L** for NOR and choose **Play game**.
   Try a disposable save and check it after a power cycle.

**Use unique filenames.** Two files with the same name in different folders
can appear separately in search while sharing an installed-game match and
save. Rename the second build on SD before installation.

## Emulators

Native GBA games run directly. For other systems, supply the bare
cartridge files in `/BREEZE/EMU/`. Breeze includes no emulators, BIOS files
or games. Use [public releases or compatible self-builds](EMULATORS.md#building-or-sourcing-an-emulator).

| Games | Emulator | SD filename |
| --- | --- | --- |
| NES | PocketNES | `pocketnes.gba` |
| GB and GBC | Jagoomba Color | `jagoombacolor.gba` |
| Game Gear and Master System | S8GBA | `s8gba.gba` |
| Atari Lynx | LodjurGBA | `lodjurgba.gba` and your own `lynxboot.img` |

[Check the files](EMULATORS.md#check-before-installing) before installing.
For upgrades from T13.2 or T13.3, use one `s8gba.gba` for both Sega
systems. Breeze no longer checks separate Game Gear and Master System files.
Existing NOR games keep their installed emulator. Back up saves first and
use a new game filename when testing a different version.

## What changed since stock Air 1.06

Stock Air already installed games from SD to NOR, ran native GBA games,
included NES and Game Boy emulation, and supported artwork, cheats, reset,
the clock and Mode B. The following changes cover the full Breeze build
through T15.7. The [changelog](CHANGELOG.md) tracks when each landed.

### Interface and browsing

- **English interface.** SD, NOR, Setup and Help share tabs, a clock,
  button hints and highlighted actions. Help shows the build, firmware
  and a QR code for the manual. Breeze removes the language picker and
  FPGA updater, preserves the stock language word and uses English cheats.
- **Readable filenames.** A Terminus 6x12 font, accented Latin characters
  and clipping keep long names inside the list. Breeze preserves CP936
  paths on disk. Choose Original, No extension or Short titles to hide
  common region and revision tags without renaming files.
- **Personalization.** Choose Lagoon, Mint or Sunrise for tabs, dialogs
  and selection highlights. Set key repeat to Relaxed, Normal or Fast.
  **Select** toggles the artwork panel and Breeze remembers the choice.
- **Large folders.** Page with the D-pad or advance to the next part from Start.
  Each part holds up to 256 folders and 512 files with natural sorting
  inside the part. File sizes, icons, position counts and messages explain
  empty folders, read errors and skipped names. The browser supports
  99-byte names and 255-byte folder paths, with a 96-byte limit for
  emulated game installs. It hides internal `/BREEZE` and `/SAVER/Breeze`
  folders.
- **File actions.** Installed markers let you jump from SD to the matching
  NOR entry. **L + Start** requests deletion of an SD file. Review the full
  path before confirming. Restore requires a game selection.

### Library and startup

- **Favorites and history.** Keep eight favorites by SD path or NOR name
  and revisit the last ten NOR launches. Remove missing favorites from the
  prompt. Breeze reports when a recently played game is gone.
- **Startup.** Resume the last selection by default or open the SD root,
  NOR games, Favorites or Recent games. You choose when to launch a game.
- **Search.** Search NOR or every part of the current SD folder. Optionally
  [include subfolders](#find-a-game). Match part of a title without regard
  to case or extension, jump by initial with **Select**, or leave the query
  empty. The keyboard accepts 24 letters, digits or spaces. **L** filters
  by system and **R** filters SD games by installed status. Searches skip
  hidden, system and dot entries and follow the browser's visibility rules.
- **Results.** Long names scroll. Inspect a name or path, locate the game,
  or cancel a scan. Recursive scans count folders and matches, flag skipped
  entries as **Partial** and cache two batches of 90 paths in memory.
  No search index is written to the card.
- **NOR order.** Choose Catalog order, Title A-Z, Recent first, Largest first,
  Favorites first or Manual order. Moving a game changes its display
  position while preserving its physical location and Mode B assignment.

### Game installation and play

- **NOR storage.** See installed games out of 64, used and free space
  within 120 MiB, a map of occupied pages and the largest contiguous gap.
  Breeze reuses gaps, shows installation progress and enables **Verify
  writes** by default.
  Removing a game and transferring FRAM in either direction require
  confirmation. Formatting requires a separate **Select + Start** confirmation.
- **Native GBA.** Choose **Install clean** or **Install + add-ons**.
  Reset and cheats work independently. When enabled, **L + R + Start**
  resets and **L + R + Select** toggles cheats once per press. Breeze
  prefers a matching `/CHEAT/Game.cht` for `Game.gba` before looking up
  the game ID in `/CHEAT/GameID2cht.bin` and `/CHEAT/Eng/`. Use **A** to
  toggle one option per group and **B** to accept. Reinstall to change installed add-ons.
- **External emulators.** PocketNES and Jagoomba Color now load from SD
  during installation. Breeze adds Game Gear, Master System and single-bank
  Lynx v1 support. The game extension selects the emulator even in mixed
  folders. Each installed game keeps its own copy until reinstalled.
- **Build options.** The full, S8 and B1 profiles have matching setup
  guides and file checkers. The [desktop preview](preview/README.md)
  adds simulated libraries, generated artwork and repeatable mGBA tests.

## Stability and recovery fixes

These safeguards include fixes made during Breeze development. In particular,
the withdrawn **Breeze T1** introduced a NOR directory buffer overrun.
T2 bounded the read. **Do not flash T1.**

### Saves and card writes

Highlight the game and choose [Start > Restore save](USER_GUIDE.md#restore-save).
Preserve Mode B progress before launching a game in Mode A. A launch
can replace the working save in cartridge memory. Before using
[Mode B transfers](USER_GUIDE.md#mode-b), back up the SD
files on a computer and check which direction you need. Manual loads of blank SD files
require a second confirmation. Unknown save types block direct transfers.

- **Three generations of history.** Only changed saves rotate. The [restore menu](USER_GUIDE.md#restore-save)
  shows each slot’s byte count or **Empty**. Slot 1 is the newest. Breeze stages a replacement in `New`,
  reopens and compares it, keeps the live copy in `Previous` and publishes
  the verified replacement before rotating history.
- **Interrupted backups.** A [pending backup](USER_GUIDE.md#pending-backups)
  remains pending until success or explicit discard. Numbered `Interrupted` files preserve interrupted
  first saves and displaced wrong-size copies. Failed blank-file creation
  cleans up known partial files. Breeze checks for suspicious blank data
  and asks before restoring blank, differently sized or unverified saves.
- **Save identity.** Native saves keep `.sav`. Platform suffixes such as
  `.gb.esv` and `.gbc.esv` separate emulated systems. Breeze validates
  pending names, multibyte characters and FAT short-name conflicts. Owner
  markers and confirmation protect ambiguous T9 imports. Copying a legacy
  save preserves the original and its history.
- **Launch checks.** Breeze checks save sizes and reads back the loaded
  range, including both SRAM banks for 128 KiB saves. Failure to record the pending backup stops launch. Manual `.mde`
  save modes work on fresh cards and undergo length, value, write and
  close checks.
- **SD errors.** Read retries reset for each batch. Failed transfers
  disable SD access and failures updating the second FAT copy are reported.

See [save migration and recovery](EMULATORS.md#save-migration-and-recovery)
before switching kernels or recovering files after a power interruption.

### NOR integrity and diagnosis

- **Catalog checks.** Listing the FW5 directory avoids bank switches and
  flash writes. Breeze checks both directory copies, checksums, page
  alignment, ranges, overlaps and allocation maps. It distinguishes an
  empty catalog from a read error. [Repair NOR catalog](EMULATORS.md#browsing-and-nor-recovery)
  checks game headers, uses a valid mirror and leaves unclaimed pages alone.
- **Allocation.** Breeze reserves paired pages in 256 KiB units, checks
  source sizes and reads, and pads partial or spare 128 KiB blocks with
  `0xFF`. It commits the catalog and allocation map after game programming
  and any enabled verification. Deletion compacts the catalog and clears
  unused entries. Interrupted erases can be retried.
- **NOR diagnostics.** Choose **NOR > A > Check reads** for one game or
  **Start > NOR storage > Check all** for the library. New installations
  include per-page checksums. Clean GBA installs can also be compared with
  a matching SD file. [Review the map and export a report](EMULATORS.md#checking-installed-games).
- **Flash writes.** Critical operations mask interrupts. Bounded waits
  detect timeouts and write-buffer aborts. Breeze checks the last programmed
  word again, verifies metadata and stops on failure. Optional block
  readback compares game data with the source.
- **Failure reports.** Installation progress stays visible. Reports identify
  the operation, affected area, address and expected and observed values
  where available. Native GBA SD read failures show the file block offset.
  Failed installs retain the SD selection.
- **Mode B.** Only the game at the first physical NOR page can transfer
  FRAM. Settings edits preserve Mode B and catalog repair can synchronize
  stale settings. Canceling format leaves the directory intact.

### Game loading, menus and preferences

- **GBA patches.** Breeze plans placement before changing the entry point,
  checks the final page, bounds writes to each page and handles IRQ sites
  across blocks. It validates patch locations against the game, preserves
  startup stack values and enforces the 32 MiB image and 8 KiB handler
  limits. Installation handles fragmented files and checks for NES markers
  on earlier pages. Use **Install clean** if add-ons cannot fit safely.
- **Reset and cheats.** Reset clears the BIOS boot selector. Breeze samples
  **L** at launch, clears selections between games, reads LF and CRLF cheat
  files and bounds groups, lines, addresses and selected writes. Malformed,
  empty or oversized selections are rejected before installation.
- **Emulator loading.** The [file checker](EMULATORS.md#check-before-installing)
  and loader check size, alignment, boot fields, entry branch, header
  checksum and game code. The loader checks Lynx BIOS and cartridge data,
  handles records across block boundaries and limits the combined image
  to 32 MiB. Only recognized legacy PocketNES builds receive the RTC patch.
- **Artwork.** Top-down and bottom-up 120x80 16-bit BMPs in `/IMGS` retain
  Air colors. Breeze checks headers and four-byte game IDs, handles mixed
  case and dots, and falls back on missing or truncated art. A separate
  buffer protects the install ID. Idle redraws no longer cover the image.
- **Selection accuracy.** Missing paths cannot silently open a namesake at
  the SD root. NOR search tracks physical slots for duplicate names.
  Manual order uses a second name identifier and ROM page to resolve ties.
- **Settings and clock.** Breeze alternates checksummed `/BREEZE/A.DAT`
  and `/BREEZE/B.DAT`, verifies writes and rolls back rejected edits in
  memory. It reads older T12 and T13 preferences. Calendar handling checks
  month lengths, leap years and year rollover and calculates the weekday.

### Test coverage and limits

Desktop tests cover menus, accents, artwork, search and paging, simulated
FAT16 saves, NOR allocation and failure cases, cheats, add-ons and emulator
loading with synthetic fixtures. Package checks cover all three profiles.
Physical FW5 timing, deep exFAT traversal
and power-loss recovery still need cartridge testing. Keep independent
backups. Header checks alone cannot establish game compatibility.

## Builds and downloads

Download the [T15.7 ZIP or standalone kernel](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.15.7). Check the installer against the
[checksum in its package](USER_GUIDE.md#check-the-download).

To build from source, run `python preview/package.py` after setting up the
[Windows toolchain](preview/README.md#build-and-run-the-standard-tests).
The full installer is `build/Breeze-0.15.7-T15.7/ezairkernel.bin`.
Only the packaged `.bin` is a cartridge update. The `.gba` preview runs in mGBA.

[GitHub Releases](https://github.com/AmosAnderson/breeze-ezflash/releases)
lists packaged versions. [T13.3](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.13.3) uses the older Sega file selection rules.
The [T13.1 prerelease](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.13.1)
uses the combined Sega emulator and searches one folder at a time.
Check the release tag before downloading. GitHub source archives omit
the installer. Older releases have their own setup instructions.

Breeze is based on the [EZ-FLASH Air 1.06 kernel](https://github.com/ezflash-team/ezairkernel/commit/ceab997cce40f87d99e03dd807818520c577b00a).
See [LICENSE](LICENSE) and the [Terminus font license](Terminus-OFL.txt).
