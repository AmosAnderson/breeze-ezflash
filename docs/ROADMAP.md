# Breeze enhancement roadmap

**Planning baseline** — Breeze 0.13.6 / T13.6 on EZ-FLASH Air FW5.
These are proposals. The numbers identify the original recommendations.
**T14.0** implements the four phases of [NOR diagnostics](#first-milestone).
**T15.6** implements [six save phases](../EMULATORS.md#save-manager)
covering items 2 and 7 and the save identity portion of item 3. These
include diagnostics, Mode B transfers, named slots, import and export,
separate installation names and recovery. FW5 hardware testing is pending.
See the [save review and test limits](SAVE_REVIEW.md).
The remaining features are proposals.

## Candidate features

| # | Enhancement | Proposed scope | Estimated effort |
| --- | --- | --- | --- |
| 1 | NOR diagnostics | Check one game or all games, compare against expected data, locate inconsistent reads and export reports. | Medium |
| 2 | Mode B dashboard | Mark the physical boot game, compare cartridge and SD saves, guide transfers and warn before replacement or removal. | Medium |
| 3 | ROM hacks and artwork | Prefer filename artwork, support custom titles and flag save collisions between different builds. | Low for artwork, higher for save migration |
| 4 | Per-game profiles | Remember install, save, cheat, reset, verification and supported emulator options. | Medium |
| 5 | Themes and accessibility | Add dark and high-contrast palettes, then allow external themes. | Medium |
| 6 | Batch installation | Select several games, preview space requirements, install in sequence and summarize results. | Medium |
| 7 | Save manager | Add named snapshots, multiple playthroughs, import and export alongside automatic history. | Medium |
| 8 | NOR space planning | Explain fragmentation, suggest removals and plan installation order. | High for a rebuild |
| 9 | Game information | Display installation details, launch counts and verification history. | Low to medium |
| 10 | Controls and startup | Make shortcuts and startup behavior configurable. | Low for menu shortcuts |

Effort is a preliminary engineering estimate. Public posts describe individual
experiences on different kernels and firmware versions. They do not establish
failure rates or confirm the same issues in Breeze.

## 1. NOR health and game integrity

Owners report [intermittent graphics and audio problems](https://www.reddit.com/r/EzFlash/comments/1yu7igt/ez_flash_air_is_so_close_to_being_usable_but_it/)
and [memory problems after upgrading](https://gbatemp.net/threads/ezflash-air-having-memory-issues-minutes-after-upgrading-to-newer-firmware.683449/).
The [Oxygen announcement](https://www.reddit.com/r/EzFlash/comments/1ye0vs8/ezflash_air_firmware_oxygen/)
describes checking installed games. These reports motivate a way to collect
evidence before a user deletes or reinstalls a game.

Breeze already checks the catalog and can compare each programmed block during
installation. A later scan should answer two distinct questions.

| Question | Evidence required | Limit |
| --- | --- | --- |
| Did the same address return different data? | Repeated reads of the same installed pages | Stable reads can still contain incorrect bytes. |
| Does the game match the expected install? | Known expected bytes or a trustworthy install-time checksum record | A mismatch alone cannot identify the cause. |

### First milestone

**Status** — Implemented in the working tree and tested in mGBA. Physical
FW5 validation is pending. The mapped ROM window returns bytes directly.
There is no separate read error signal, so two identical incorrect reads
remain indistinguishable from correct data in this phase.

**User story** — From the NOR game menu, choose **Check reads** for an existing
game, see progress, cancel with **B** or inspect the result without changing
the cartridge contents or SD card. No original ROM or reinstall is required.

1. **Define results and write tests first.** Extend [the NOR test harness](../preview/nor_test.c)
   and [its runner](../preview/test_nor.py) with a simulated page reader.
   Track completed pages, total pages, first differing NOR byte address,
   observed values and count of affected pages. Distinguish cancellation,
   an invalid range and an incomplete read from a completed scan.
2. **Validate the selection.** Resolve the displayed game to its catalog entry
   even under sorting or filtering. Require a valid catalog and check the
   entire allocation before mapping any page. Use the physical start
   `rompage << 17` and allocated `filesize`, including padding. Reject
   zero, misaligned, overflowing or out-of-range spans. Never scan system areas.
3. **Implement bounded reads.** Follow the bank mapping in
   [bzCompareBlock](../source/NORflash_OP.c). Copy one 128 KiB page to the
   existing buffer, restore the kernel mapping, then remap and compare.
   Keep mapped code in RAM and restore the original bank and interrupt
   state on every exit. Return to the kernel before drawing or polling keys.
   Keep scan results separate from installation errors.
4. **Add the menu action.** Update [NOR_list_MENU](../source/ezkernelnew.c),
   menu labels and [preview UI](../preview/menu.c). Test both the ordinary
   and Mode B menus. Show the game, pages checked and cancellation hint.
   Preserve the selection on return. The install-time **Verify writes**
   preference should have no effect on an explicit scan.
5. **Explain the result.** Use “Reads consistent” for a completed matching
   scan and “Reads differed” with the first address for a discrepancy.
   Show partial counts on cancellation. Never label an interrupted scan
   successful. A consistent result makes no claim about original ROM contents
   or future hardware reliability.

### Acceptance checks

- Simulate matching reads, a single transient difference, repeated differences,
  stable incorrect data, an invalid catalog and cancellation after a page.
  Stable incorrect data should pass consistency alone and fail a later
  comparison against a known reference.
- Exercise the first and last legal pages, a game crossing an 8 MiB mapping
  boundary, a spare padded page and duplicate titles in a reordered list.
- Assert zero erase, program, catalog commit, repair, save transfer and SD
  write calls. Check bank and interrupt restoration on every return path.
- Run the [preview suites](../preview/README.md) sequentially. Build the NOR
  test before running it and rebuild the UI preview before checking menus.
  Confirm kernel size and RAM use still fit the supported profiles.
- On a backed-up FW5 Air, scan a known game twice, cancel mid-scan, return
  to browsing and launch the selected game. Check an emulated title and the
  Mode B entry too. Record timing and confirm saves and catalog are unchanged
  by scanning. Simulated tests cannot establish physical read reliability.

### Phases 2–4

**Phase 2 — Implemented.** Select a matching clean GBA file on SD to compare
its prepared representation against NOR.
The [native installer](../source/NORflash_OP.c) calls
`GBApatch_Cleanrom_NOR` even for clean installs and pads allocations with
`0xFF`. Comparing the raw file blindly could produce misleading results.
The [emulator installer](../source/ezkernelnew.c) also combines a core,
system-specific data and a game.

Both installers compute per-page CRC32 checksums from final buffers before
programming. A versioned extension in both existing NOR catalog sectors
keeps the record with the game. Each catalog write programs an extra 3,972
bytes per copy without an extra sector erase. Physical testing must cover
write timing, interrupted updates, rollback and mixed-version cards.

**Phase 3 — Implemented.** **Check all** scans occupied allocations in
physical order. Each suspect page gets one retry. Results retain the first
discrepancy, a map and per-game details, including partial scan coverage.

**Phase 4 — Implemented.** The [results screen](../source/diagnostics.c)
can export a new verified text file on explicit confirmation. See
[controls and interpretation](../EMULATORS.md#checking-installed-games).
Automatic avoidance of suspect regions remains a separate proposal requiring
physical evidence.

## 2–10. Follow-up designs

### 2. Mode B dashboard

[GBAtemp save discussion](https://gbatemp.net/threads/ez-flash-air-save-problem.675309/)
and [Reddit save reports](https://www.reddit.com/r/EzFlash/comments/1ndqea5)
highlight uncertainty around transfers. Show the first physical NOR game's
name, save size, SD availability, FRAM comparison and backup status. Offer
backup, load, history and instructions. Explain why display order cannot
change the boot slot. Guide reassignment and offer backup before overwriting
different data. Never infer which copy is newer from a mismatch alone.

### 3. ROM hacks and artwork

An [Oxygen user](https://www.reddit.com/r/EzFlash/comments/1ye0vs8/ezflash_air_firmware_oxygen/)
reported several hacks sharing one image. Try `/IMGS/Custom/<ROM stem>.bmp`,
then an optional per-game identifier, existing game ID artwork and finally
a system default. Support emulated systems, custom titles and optional metadata.
Warn when names in different folders would share a save. Design separate
save identities with reversible migration and preserved history before
changing existing save paths.

### 4. Per-game profiles

The [Air firmware fix announcement](https://www.reddit.com/r/EzFlash/comments/1yd0p0x/ezflash_air_firmware_fix/)
describes game-specific settings. Consider `/BREEZE/Profiles/` for clean or
add-on install, save type, reset, cheats, verification and artwork preferences.
Provide reset to defaults and flag changes requiring reinstallation. Expose
scaling, palettes, frame skipping, borders and mappings only where the
selected emulator supports them.

### 5. Themes and accessibility

An [Air theme request](https://www.reddit.com/r/Gameboy/comments/1s1hmb6)
and [Simple Theme project](https://gbatemp.net/threads/ezflash-air-simple-theme-pre-alpha.680936/)
suggest interest in personalization. Keep Breeze as the default. Prototype
Midnight, Graphite, Glacier, Terminal and High Contrast palettes. Test on
unlit screens. Later, load validated theme files from SD with a built-in fallback.

### 6. Batch installation

[Owners discuss long installation times](https://www.reddit.com/r/Gameboy/comments/1vixehx/need_advice_on_ezflash_air_durability_nor_write/).
Preview a multi-select queue with allocation sizes, contiguous gaps and
already-installed games. Verify each installation, stop safely on failure
and summarize completed, skipped and remaining games. Support cancellation
between games.

### 7. Save manager

Keep the three automatic generations separate from named, user-controlled
snapshots. Support multiple playthroughs, import, export and restore with
size checks and a backup before replacement. Label these as game saves
to avoid [confusion with emulator save states](https://www.reddit.com/r/EzFlash/comments/1tggg1f).

### 8. NOR space planning

Build on the allocation map. Show how much contiguous space a game needs,
suggest installation order and preview which removals would create a large
enough gap. Defer any backup-assisted rebuild until recovery from interrupted
writes and preservation of the Mode B slot have been tested on hardware.

### 9. Game information and statistics

Show game ID, ROM and allocated sizes, save type, installed add-ons,
emulator version, install date, launch count, last launch and last integrity
check when known. Mark unavailable history clearly. Investigate whether
playtime can be measured reliably across sudden power-offs.

### 10. Controls and startup

Allow custom reset and cheat combinations, shortcuts to favorites and
recent games, optional install prompts and startup preferences. Detect
conflicts, preserve recovery confirmations and provide a way to restore defaults.

## Suggested sequence after the first milestone

Continue expected-data verification alongside artwork and duplicate-save
warnings. Follow with Mode B and save tools, then profiles, batch installation
and storage planning. Fit themes, information screens and shortcuts around
hardware validation. Before a stable release, publish FW5 compatibility
results, recovery instructions and known limitations.
