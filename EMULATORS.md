# Breeze 0.13.3 / T13.3 setup and reference

**EZ-FLASH Air on FW5 only.** This build has passed desktop tests.
Physical cartridge testing is pending. Check the version in Help before
installing. The kernel does not update the FPGA.

[Install or upgrade](#installing-and-updating) |
[Card layout](#card-layout) |
[Search and controls](#t133-library-controls) |
[Save recovery](#save-migration-and-recovery) |
[NOR recovery](#browsing-and-nor-recovery) |
[Troubleshooting](#troubleshooting)

**Supported systems** include native GBA, NES, Game Boy, Game Boy Color, Game Gear, Master System, Atari Lynx.
The included checker matches the kernel profile. Native games need no
emulator. For other systems, Breeze copies the emulator into NOR flash
during installation. Replacing an emulator on the card affects future
installs only.

## Installing and updating

**Coming from T13.2?** The full build needs only a kernel update. Keep
your emulator files, settings and installed NOR games. If you use a
reduced build, check that you have the intended profile before updating.

1. Finish any pending save backup in the old kernel. Copy the entire
   microSD to your computer. Include `SAVER/Breeze/`, `BREEZE/EMU/` and
   both preference files, `BREEZE/A.DAT` and `BREEZE/B.DAT`, if present.
   Keep a known working kernel for rollback.
2. For a kernel upgrade, copy `ezairkernel.bin` to the microSD root.
   In a source build, find it in `build/Breeze-0.13.3-T13.3/`. With power off,
   insert the card in Mode A. Hold **R** during power-on, confirm with
   **A**, keep power stable and follow the completion prompt. Check Help
   for **Breeze 0.13.3 / T13.3** and **FW5**. Skip this step for later emulator swaps.
3. For emulation, copy trusted cartridge builds to the [paths below](#card-layout).
   Do not use ZIPs, multiboot builds, or compilations with games or BIOS
   data already appended. Keep **Verify writes** enabled in Breeze settings.
4. Select a game on **SD**, press **A** and confirm. Select the installed
   entry on **NOR** and choose **Play game**. Test controls, sound, saves
   and reloading after a power cycle with a disposable save first.

### Switching builds

Power off and replace just the emulator file on SD. To compare two builds,
install a copy of the game under a new base name. For example, `Test A.gb`
and `Test B.gb` have separate saves. Changing a folder alone does not
isolate a save. NES, GB and GBC use separate save names.

To reuse a name, finish pending backups, copy `SAVER` to your computer,
remove only that NOR game and reinstall it from SD. Avoid **Format NOR**.
Changing emulator versions does not convert old saves or save states.
For rollback, restore the previous emulator and reinstall affected games.
To restore an older kernel, repeat the Mode A procedure with its update
and use emulators that version accepts. Preserve newer saves separately
before restoring anything. If the older kernel cannot read the preferences,
restore its matching `A.DAT` and `B.DAT` from your backup with the power off.

## Card layout

Create `/BREEZE/EMU/` on the microSD and copy just the files you need.
The game extension selects a fixed filename and a four-byte GBA game code.
Keep games in normal folders outside the hidden `BREEZE` directory.

| System | Game | Filename in /BREEZE/EMU/ | Required game code | Example save in /SAVER |
| --- | --- | --- | --- | --- |
| Native GBA | `Example.gba` | None | None | `Example.sav` |
| NES | `Example.nes` | `pocketnes.gba` | `PNES` | `Example.nes.esv` |
| Game Boy | `Example.gb` | `jagoombacolor.gba` | `GMBC` | `Example.gb.esv` |
| Game Boy Color | `Example.gbc` | `jagoombacolor.gba` | `GMBC` | `Example.gbc.esv` |
| Game Gear | `Example.gg` | `gggba.gba` | `GGGE` | `Example.gg.esv` |
| Master System | `Example.sms` | `smsgba.gba` | `SMSE` | `Example.sms.esv` |
| S8GBA fallback | `.gg` or `.sms` | `s8gba.gba` | `S8GE` | Same as the dedicated emulator |
| Atari Lynx | `Example.lnx` | `lodjurgba.gba` | `LODE` | `Example.lnx.esv` |

Lynx also requires your own `/BREEZE/EMU/lynxboot.img`.
Keep the spelling `jagoombacolor.gba` even if your source directory uses another name.
Use extracted files. Limit emulator game filenames to 96 bytes including
the extension. Use unique filenames across folders. For example, name two
regional releases `Rally (USA).gb` and `Rally (Europe).gb`. Folder names
alone cannot separate their saves or installed-game matches.

## Save migration and recovery

**Finish pending backups in the old kernel before upgrading or downgrading.**
Copy the entire `/SAVER/` folder to a computer first, including `Breeze`.
If T13.3 finds pending emulator data without a known owner, check the target
name before approving a backup. Keep the card inserted and power stable
while a file is being written. Recovery cannot guarantee an intact FAT
filesystem after power loss.

- A native `Game.gba` uses `Game.sav`. An emulated `Game.gb` uses
  `Game.gb.esv`. Different folders do not separate saves. Keep names unique.
  If a name resolves to another file's short FAT alias, stop and check the
  long filenames on a computer, including the matching `.mde` save mode.
- T9 used a shared stem for GB, GBC and NES. Its save for `Alpha.gb.nes`
  has the same filename as the T10 save for `Alpha.gb`. Confirm **Assign
  save and backups?** only if the existing file and history belong to the
  displayed game. Press B if unsure. After confirmation an empty file in
  `/SAVER/Breeze/Owners/` records that choice. Keep these markers with the
  saves. A claimed name is excluded from legacy imports for other titles.
- For an older shared `Example.esv`, confirm the copy only for its owner.
  Breeze can offer a surviving legacy backup if the live file is missing.
  Press B to decline, then A to start fresh or B again to cancel. The old
  file and history stay in place. Shorten and reinstall older emulated
  titles over 96 bytes. Copy matching saves under the new names first.
- **Start > Restore save** lists slots 1 to 3, newest first. If only an
  older slot survives, restore it before play. Emulator saves must be
  65,536 bytes. Installed GBA titles use their NOR save mode. No-save mode
  disables restore. A GBA title without a NOR match requires confirmation
  of an unverified size. Check the mode before using a restored save.
  A blank backup or a different live size requires separate confirmation.
- Breeze verifies the replacement in `New`, moves the live file to
  `Previous` and publishes the replacement before rotating history. An
  interrupted operation can leave files in those folders. Recovery keeps
  additional copies and displaced wrong-size saves in
  `/SAVER/Breeze/Interrupted/`, adding numbered suffixes as needed.
  Back up these files before examining them. A staged file can be incomplete.
  Breeze checks SRAM after loading both banks before scheduling a backup.

## Browsing and NOR recovery

Each SD part holds up to 256 folders and 512 files, including non-games.
The card's directory order determines each part. Breeze sorts within it.
Use Right at the end or Left at the start to cross parts. **Start** also
offers a parts screen for large folders. Names over 99 bytes are skipped.
The limits screen reports the count. Folder paths must fit in 255 bytes.
Confirmations show complete paths. Press A for more text when prompted,
then check the name and extension before confirming.

On a catalog error use **Start > NOR storage > Repair NOR catalog**.
Breeze checks each sealed directory independently. Repair uses the valid
mirror first, checks game headers and can synchronize a stale Mode B setting.
Leave Mode B off until repair completes. **Unclaimed NOR pages** means an
older allocation map records games the directory cannot account for.
Repair leaves those pages alone. Keep your SD originals and save backups.
Odd page starts or lengths also prevent normal use.

**Erase all NOR games** removes the catalog before erasing data. It requires
a separate confirmation and Select + Start. If interrupted after clearing
the catalog, open **Start > NOR storage** on the empty cartridge and use
**A** to retry the erase. This cannot restore deleted games.

Reinstall native games to apply new reset or cheat settings. If **Use clean
install** appears, choose Clean. Breeze could not verify the interrupt
patch sites or reserve space for the add-on.

## Building or sourcing an emulator

Use the [upstream sources](#distribution) or another trusted implementation
of the same cartridge format. Follow that project's GBA cartridge build
instructions and initialize its pinned submodules where applicable.
For the private Breeze editions, run `python build.py` and
`python test_cart.py` in each checkout using the toolchain described in
its README. Use the final `build/*.gba` cartridge, without extra padding,
a builder wrapper or an appended game. The emulator must look for data
at its actual file end. Check the game code in the build configuration.
Renaming a different emulator cannot make it understand the format.

### Check before installing

The included `check_emu.py` uses Python 3 and the standard library. It
reads the named files without executing or modifying them. From the kernel
source root, substitute your card drive for `K:` and run the relevant checks.

```powershell
python preview/check_emu.py K:/BREEZE/EMU/pocketnes.gba
python preview/check_emu.py K:/BREEZE/EMU/lodjurgba.gba K:/BREEZE/EMU/lynxboot.img
```

In a packaged folder use `python check_emu.py` with the same arguments.
The checker prints SHA-256 and the expected copy or RTC action. Exit status
0 means all requested files passed. Compare SHA-256 with the builder's
trusted release information when available.

**Only run code you trust.** The checks below cannot authenticate an
emulator, detect arbitrary damage to its body, or prove that its game
loader, clock, mapper and save routines work. A damaged or incompatible
build can still boot to a black screen, crash or corrupt saves. NOR
verification compares written data with the requested bytes.

### What T13.3 checks

All numeric offsets below are hexadecimal unless a byte count is given.

- Emulator length from 196 to 262,144 bytes inclusive, divisible by four.
  The lower bound allows a 192-byte header and one instruction. The
  upper bound is two 128 KiB loader blocks.
- A little-endian ARM unconditional branch at offset `00` with byte `EA`
  at `03`. The target is 8 plus four times the low 24 bits and must
  point from `C0` through the last complete instruction in the file.
- Standard 156-byte GBA boot field at `04..9F` with CRC32 `D0BEB55E`,
  the exact case-sensitive game code at `AC..AF` and `96` at `B2`.
- The low byte of the sum of bytes `A0..BD` plus `19` must be zero.
  Different titles and versions are allowed with a corrected checksum.
- A nonempty game and a combined image of at most 32 MiB before padding.
  Breeze checks that the NOR directory has space and reserves one
  contiguous allocation rounded up to 256 KiB. It writes 128 KiB blocks
  and pads the entire allocation with `FF`, including any unused page.
  Verify writes covers the padding too. The limit is 64 NOR entries.
- The whole emulator must be readable before allocation. For files over
  128 KiB the loader checks the tail again against its first read during
  installation. A change or read failure aborts the new entry. Previously
  written blocks may already have changed.

## Appended data formats

There is no padding between the executable, records and game bytes.
All sizes and flags are little-endian. The loader uses the following
layouts for each system. Supported game formats and mapper coverage also
depend on the emulator. Breeze does not convert game formats.

### Game Boy and Game Boy Color

Append the complete raw GB or GBC game immediately. No extra record.

### NES and RTC

Append a 48-byte zeroed record with ASCII `SAVE` at byte 0 and the full
game length as a 32-bit integer at byte 32. Then append the complete
iNES file including its header.

Only two legacy PocketNES fingerprints trigger the Air RTC adjustment.
Breeze writes `C0 46` in the in-memory copy at the listed offset.
The SD executable remains unchanged. Every other build must implement
Air RTC support itself if required. Matching a legacy length alone never
selects a patch.

| PocketNES | Bytes | CRC32 match | Offset |
| --- | ---: | --- | --- |
| 2013 | 85,048 | Entire file `D2070C1F` | `1EA0` |
| 2020 | 143,220 | First 131,072 bytes `06AC0E1F` and remaining 12,148 bytes `F826BDF4` | `CF3C` |

### Game Gear and Master System

Since T13.2, Breeze prefers `gggba.gba` for `.gg` and `smsgba.gba` for
`.sms`. An existing `s8gba.gba` still works when the dedicated file is
absent. A swapped, unreadable or invalid dedicated file stops installation.
Check the exact files you use with the matching package checker.

```powershell
python check_emu.py K:/BREEZE/EMU/gggba.gba K:/BREEZE/EMU/smsgba.gba
python check_emu.py K:/BREEZE/EMU/s8gba.gba
```

Replace `K:` with the card drive. For a private B8 build, open **L+R > About**
on a newly installed game to check the selected emulator. Boost is the
default. Fast and Boost skip sprite collision and overflow flags. Boost
also approximates CPU behavior. If a game glitches, select **Normal**
under **Machine > Performance** and reset.

Append one 64-byte record followed by the unheadered game. Raw games must
be 8 KiB through 2 MiB and divisible by four. The extension controls mode,
even when a `.sms` file is in a Game Gear folder. SG-1000 is excluded.

The record begins with ASCII `SMS` and byte `1A`. Byte offset 4 holds a
32-bit game length. Byte 8 is 4 for Game Gear or 0 for Master System.
The 32-byte title begins at decimal offset 32. It contains up to 31
filename bytes followed by zero padding. Nonprintable and non-ASCII bytes
become underscores. All other fields are zero.

With Breeze Sega emulators, use B and A for buttons 1 and 2. Start is Game Gear
Start or Master System Pause. Open the menu with **L+R**. For battery saves,
save in the game and choose **File > Save NVRAM**. Wait for confirmation and
allow Breeze to finish the next save backup. Game Gear EEPROM is unsupported.

### Atari Lynx

Supply an uncompressed 512-byte `lynxboot.img` with
[CRC32 0D973C9D](https://github.com/libretro/libretro-handy/blob/master/lynx/rom.h).
This check remains mandatory. Each NOR installation stores its own BIOS copy.

Use a 64-byte `LYNX` v1 header and exactly one 64, 128, 256 or 512 KiB
bank. The first page size at byte 4 must be 256, 512, 1024 or 2048 and
the payload length must equal 256 times that value. The second page size
at byte 6 must be zero and the version at byte 8 must be 1. These three
fields are 16-bit. Rotation at decimal byte 58 must be 0, 1 or 2 and
AUDIN at byte 59 must be zero.

Append an ALX record, the BIOS, another ALX record and the entire LNX file
including its original header. Each 64-byte record starts with ASCII
`ALX` and byte `1A`. Byte 4 holds the 32-bit length of the following
data. Decimal byte 16 is 1 for BIOS or 0 for game. The title at decimal
byte 32 uses the Sega filename rules above, with `lynxboot.img` for BIOS.
All other fields are zero. The two records and BIOS add 640 bytes.

Breeze LodjurGBA B2 and B3 show animated dots until the display gains contrast,
the menu opens or roughly 30 seconds pass. The dots follow the display
clock. Use **L+R** for the menu, **A** to select and **B** to return.
B2 saves settings only. B3 can read the older settings and supports
93Cxx EEPROM when the game declares a supported device in its LNX header.
After saving in the game, open **L+R** and let the write finish before
switching off. Let Breeze back up SRAM on the next boot.

B3 also has one compressed **File > Save State** slot if the snapshot fits.
An oversized snapshot leaves the old one intact. Load with the same game
and machine. Loading a snapshot restores its in-memory EEPROM. Choose
**Save EEPROM** to keep that version or **Load EEPROM** to return to the
separate battery save.

## T13.3 library controls

| From the browser | Action |
| --- | --- |
| D-pad | Move up or down. Left and Right page through a list. |
| **L** from SD / **R** from NOR | Go to NOR / return to SD. |
| **R** from SD | Open Setup. From Setup, **R** opens Help and **L** returns to the library. |
| **A** / **B** | Open a folder or game menu / go back. |
| **Start** | Open the library menu for favorites, recently played games, restore, storage, settings and search. |
| **Select** | Toggle cover art. Inside search, Select has a different role. |
| **L + Start** on an SD file | Request deletion. Check the full path before confirming. |

### Search and locate

Press **Start** on SD or NOR and choose **Search / filter / A-Z**.

- Use the D-pad and **A** to type up to 24 letters, digits or spaces.
  **L** cycles systems. On SD, **R** cycles All, Installed and Uninstalled.
  Installed status uses the same filename comparison as the SD browser.
- Press **Start** for a partial title search, or leave the text empty for
  all matches. **Select** uses just the highlighted letter or digit as the
  first character. Both searches respect the filters.
- SD search starts in the **current folder only**. To search that folder
  and its descendants, press **Up** from the top keyboard row, then **A**
  on **Include subfolders**. Press **Start** to search. The checkbox stays
  set until you turn it off or restart. It never changes NOR search.
- To search the entire visible card, start at the SD root. No particular
  game folder names are required. The browser omits hidden, system and
  dot entries and hides BREEZE under the root and SAVER. Only supported
  game extensions appear. NOR results follow the current display order.
- **B** cancels a scan or returns to editing. Use **Left / Right** to page.
  Long titles scroll. Recursive results show the selected game's folder.
  Press **Select** for the full path, **A** for another page and **B** to
  return. **Partial** means some entries exceeded browser limits or could
  not be opened. Keep names within 99 bytes and folder paths within 255
  bytes. The filesystem can also limit directory depth.
- **A** locates the game in the browser. After a recursive search, press
  **B** immediately to reopen the same results at your selection. Press
  **B** again to edit the query in the original folder. Moving or taking
  another browser action ends this shortcut. No SD index is written.

**Example.** Starting in `/Games/Handheld/` with **Include subfolders**
enabled finds games under `/Games/Handheld/USA/` and
`/Games/Handheld/Europe/`. It skips `/Games/Console/`. If both results
have the same name, inspect the full path before choosing one. The
installed filter compares filenames across all folders.

### Favorites, sorting and startup

- **Start > Add favorite** stores up to eight favorites. SD favorites use
  the full path. NOR favorites use the installed name. **Recently played**
  lists up to ten NOR launches. Selecting an entry locates it in the browser.
- On NOR, highlight a game and open **Start > NOR order / move**. Choose a
  sort by catalog, title, recent play, size or favorites. To set a custom
  order, choose **Move selected game** and pick the final row. A move
  saves the displayed order as Manual. New titles follow the saved rows.
  Favorites first uses NOR favorites. Sorting leaves the physical games,
  saves and Mode B boot slot in place.
- In **Start > Breeze settings > Startup**, press **A** to cycle Last
  selection (default), SD root, NOR games, Favorites and Recent games.
  Exit with **B** or Save and return. Startup never launches a game.

### Preferences and rollback

T13.3 uses the T13.1 and T13.2 preference format and reads T12 and T13
settings. T13 and earlier cannot read newly saved preferences.
If T13 had two games with the same order identifier, their original relative
order is unavailable. Move a game once to save the new, more precise order.
A failed settings write restores the previous choices in memory.
For rollback, back up both existing preference files in /BREEZE (A.DAT
and B.DAT) along with your SAVER directory before upgrading.

## Troubleshooting

| Message or symptom | What to do |
| --- | --- |
| No games found | Check the current folder, **Include subfolders**, text, system and installed filters. Clear the text and press Start to list every match. |
| **Partial** | Some names or paths were too long, or a subfolder could not open. Check the limits above. Starting in a smaller folder can help isolate the problem. |
| **File no longer found** | Breeze could not locate the original SD path. Check the card and search again. |
| **Preferences not saved** | The previous settings are active. Check card space, write protection and the `BREEZE` directory before retrying. |
| **Emulator missing** | Check the displayed path, doubled extensions and nested folders. Extract the executable first. |
| **Check emulator file** | Run the checker. Check game code, alignment, header and readability. If it passes locally, recheck the copy on SD. |
| **Check emulator version** | Check Help. T8 and earlier profiles use the older per-build rules. |
| **Missing Lynx BIOS** or **Check Lynx BIOS** | Check the path, length and CRC32 of the uncompressed boot ROM. |
| **Unsupported Lynx ROM** | Check the LNX header and single-bank length. |
| **Check Sega ROM** | Check the raw game against the format limits above. |
| **Shorten game filename** | Use at most 96 bytes including extension for any emulated game. |
| **Image too large** | The game, executable and any records or BIOS must fit together in 32 MiB. |
| **Already installed** | Play the existing entry or use a unique game name for testing. |
| NOR storage screen | Check **Largest gap** and the 64-entry limit. Free SD space is separate. |
| **SD read failed** | Check the game file on the microSD. The offset marks the start of the failed native GBA file block. A short read means fewer bytes arrived than requested. |
| **Game erase failed**, **Game program failed** or **Game verify failed** | Leave verification enabled. Photograph the report and progress before pressing B. Record whether the same NOR address recurs. Avoid formatting the cartridge. |
| **Mirror**, **Settings** or **Directory** failure | The catalog update may be incomplete. Check the NOR tab for recovery instructions before attempting another install. Preserve your saves and avoid formatting. |
| **NOR write/verify failed** or **NOR or SD error** | Check media, file readability and filename. Keep verification enabled, back up the card and investigate repeated errors. |
| Black screen or wrong game | Check the append format and emulator source. Try a known working build under a new game name. Header checks can pass a multiboot image, an already populated cart, or a build with a damaged body. |

During installation, a NOR offset is an absolute byte address on the
cartridge. A program failure identifies the last word of a 64-byte write
buffer or a single metadata word. A verify failure gives the first
mismatched 16-bit word. On a timeout, timing limit or buffer abort, the
read value can be a status sample. A failure at one address alone does
not establish that the sector is damaged.

## Reference files

These SHA-256 values identify specific examples. Other builds can pass T13.3.

| Example | SHA-256 |
| --- | --- |
| PocketNES B2 | `182ee3a3b5c82d37d377ba64bceaad0edf3639eed99a0518b0656e6b1b5940b6` |
| PocketNES B1 | `2cf8f9038b456babeea0fed317814e39be17cc8aa22acb4927c93c0e30b0e194` |
| Jagoomba Color B2 | `d7e546c5232a16d6e2fbf8199d8aeb4cb60636c60b4976626fc27a1f42a5247f` |
| Jagoomba Color B1 | `5255b6b2db1184e2fc88ddb90429d00c3f0ae6d995e00b912841b0ae6a5bf29a` |
| S8GBA B8 dedicated GG | `740b9bc8fdf9eb4bc0d28ba01704057a5ea95ac04e685fa2a5b4f31c6233980b` |
| S8GBA B8 dedicated SMS | `feab0e217ca8f7a5468216a00b150fc4d803bdc01a7f39f6f95aedf9f5ad2c9a` |
| S8GBA B8 combined | `3a8639c6809dd5bf4a73d13fd9b4824357788359d8fdc39fd7f925b11dd8b2d2` |
| S8GBA B2 | `8ef8adcd944e48fc4cdbf3d3e6deff62892ea7002a397b5cc15efeae2fb200da` |
| S8GBA B1 | `a3359d98510b7b83c030e373eaf22250a38712c5ffc86c0033a6f4a135b6e657` |
| LodjurGBA B3 | `b724a7697c29ea81a15ce3df21f74e9c9a5319ae4ef7414c33788ebb0d94bdbf` |
| LodjurGBA B1 | `0e764e66bcdf947116cf0be108ef50f8db7d028d1fd4971ed6e0b177630be638` |
| LodjurGBA B2 | `50daea589910c721f76ca2a2ac596ba5687a79e39fb6287371b94f385c743c43` |
| PocketNES 2020 | `86eb6e690b0ff4ab089a6cb78b0bf7cab1f4e96dd8e62df2ae9325582c3673e2` |
| PocketNES 2013 | `81e24ba79ebca4a4b874fc30cd201822e8b0655f36d20187c3828288f1d8ed7a` |
| Jagoomba Color v0.5 | `fc78a8ede153ec5f9ff17e81b63597f29aeb5c26ead4a1cc268482b7ad4a91e0` |

## Distribution

See [third-party notices](THIRD_PARTY_NOTICES.md) for kernel dependencies,
license terms and the source for the startup code.

Breeze builds the kernel without embedding emulator binaries. The following
upstream versions are the starting points for the separate Breeze B1 builds.

| Emulator | Original source |
| --- | --- |
| PocketNES | [Dwedit/PocketNES 1-4-2020-B](https://github.com/Dwedit/PocketNES/tree/1-4-2020-B) |
| Jagoomba Color | [EvilJagaGenius/jagoombacolor v0.5](https://github.com/EvilJagaGenius/jagoombacolor/tree/v0.5) |
| S8GBA | [FluBBaOfWard/S8GBA v1.1.9](https://github.com/FluBBaOfWard/S8GBA/tree/v1.1.9) |
| LodjurGBA | [FluBBaOfWard/LodjurGBA v0.1.5](https://github.com/FluBBaOfWard/LodjurGBA/tree/v0.1.5) |

Upstream code remains subject to the terms provided by its respective
copyright holders. Breeze grants no additional rights to that code.
Preserve all applicable notices and component licenses, including those
for miniLZO in PocketNES and Jagoomba Color.

Keep emulator source, binaries and BIOS files separate from kernel releases.
Permission to redistribute the complete emulator builds remains unconfirmed.
Review older previews, release files and Git history for embedded copies
before publishing.
