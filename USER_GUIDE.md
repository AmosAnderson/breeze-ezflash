# Breeze user guide

**Breeze 0.15.7 / T15.7 · EZ-FLASH Air · FW5**

Use Breeze to install games from a microSD card, play them from the cartridge, and keep separate copies of your progress. The screens in this guide come from mGBA with sample data. T15.6 users will find different save controls in this release. Physical FW5 validation is still pending.

> **If progress is missing, stop before launching another game.** Finish any pending backup first. If you played in Mode B, [review the transfer directions](#mode-b) before loading anything into cartridge memory. For missing files, go to [Restore save](#restore-save).

| I want to… | Go to |
| --- | --- |
| Set up a card or update Breeze | [Installation](#installation) · [Card layout](#card-layout) · [Emulators](#emulators) |
| Upgrade from T15.6 | [Keep named snapshots](#upgrading-from-t156) · [Separate game versions](#separate-game-versions) |
| Play a game and confirm my save | [First game](#first-game) · [Pending backups](#pending-backups) · [Controls](#controls) |
| Find a game or rearrange the library | [Search and organization](#search-and-organization) |
| Change the clock, add cheats or show art | [Settings](#settings) · [GBA add-ons](#gba-add-ons) · [Cover art](#cover-art) |
| Recover a backup or separate game revisions | [Restore save](#restore-save) · [Separate game versions](#separate-game-versions) |
| Move progress between devices | [Computer backups](#computer-backups) · [Mode B](#mode-b) |
| Diagnose a problem | [Restore save](#restore-save) · [NOR checks](#nor-checks) · [Troubleshooting](#troubleshooting) |
| Free space or revert an update | [Storage and removal](#storage-and-removal) · [Rollback](#rollback) |

## Installation

Use a working Air microSD card, a card reader and a computer. A first Breeze installation also requires FW5. If you already have T15.7 and only want to add games, skip to [Card layout](#card-layout). Adding or replacing a player requires no kernel update.

### Before updating

1. Confirm the cartridge is an **EZ-FLASH Air already running FW5**. With Breeze installed, press **R** from SD for Setup, then **R** for Help. Check the firmware on the bottom line. If you cannot confirm FW5, stop. Breeze leaves the FPGA unchanged and cannot perform a firmware migration.
2. Finish any pending save backup in the old kernel. If you use Mode B, preserve its progress before changing kernels. Copy the entire microSD to a computer, including `SAVER` and `BREEZE`. Keep a known working installer for rollback.
3. Download the [T15.7 release](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.15.7). Extract the full ZIP on your computer for the guide, checker and checksum, or download the standalone kernel and use the checksum on the release page. Choose a release asset. The automatic source archives lack the installer.

### Upgrading from T15.6

T15.7 keeps the live saves and three automatic backups. It leaves the T15.6 `Slots`, `Safety`, `Imports` and `Exports` folders under `/SAVER/Breeze/` on the card. T15.7 has no Save Manager menu for opening them.

1. After backing up the card, use **Export** on each named snapshot you want to keep handy while still running T15.6. Wait for **Export verified**. Record which game and revision each export belongs to.
2. Power off and copy the new folders from `/SAVER/Breeze/Exports/` to your computer. Keep the original card backup separately.
3. After updating, use [Computer backups](#computer-backups) if you want a particular exported save to become the live save. If you already upgraded without exporting, preserve the entire folder tree. Keep slot data and labels together for use with T15.6.

Existing games installed under alternate names still use those installed names for saves. See [Separate game versions](#separate-game-versions).

### Check the download

These SHA-256 values apply only to the original **full T15.7 release**. For B1, S8 or a local build, use the checksum supplied with that build.

| Published asset | SHA-256 |
| --- | --- |
| `ezairkernel.bin` | `7ffc7076bc08728c322e494666b67dc2e992ded4824bf8f3209b18610d860a6d` |
| `Breeze-0.15.7-T15.7.zip` | `742e70511f9160dae9cfd1369f9b58dfe1410f7f84d3932eb25ae9bd6ed29e93` |

Compare the SHA-256 of `ezairkernel.bin` with `SHA256.txt` in the same package. On Windows, run `certutil -hashfile ezairkernel.bin SHA256` from that folder. On macOS use `shasum -a 256 ezairkernel.bin`. On Linux use `sha256sum ezairkernel.bin`. Check that all digits match before proceeding.

### Apply the kernel

1. Copy **ezairkernel.bin** to the very top of the microSD. For example, if Windows assigned drive G, the path is `G:\ezairkernel.bin`. Keep the ZIP, Python checker and desktop preview on your computer.
2. Safely eject the card. With the console powered off, insert the card and set the Air to **Mode A**.
3. Hold **R** while powering on. Confirm with **A**. Keep power stable and the card inserted until the update finishes. Follow the completion prompt.
4. Open Help. Check for **Breeze 0.15.7 / T15.7** and **FW5** on the full build. The B1 and S8 source builds display their profile names. **K1.06** identifies the underlying Air kernel. **PREVIEW** identifies the desktop demo.
5. Leave **Start > Breeze settings > Verify writes** on. [Test a disposable save](#first-game) before relying on the new installation.

## Card layout

**SD** is the removable card. **NOR** is the cartridge's internal game storage. **Cartridge save memory** holds working progress. A normal launch loads a save into that memory. Breeze copies progress back to SD when you next return to the kernel.

This example uses optional game folders. You can choose different names.

```text
/
  ezairkernel.bin
  Games/
    GBA/Rally.gba
    GB/Puzzle.gb
  BREEZE/
    EMU/jagoombacolor.gba
  CHEAT/Rally.cht
  IMGS/A/B/ABCD.bmp
  SAVER/
    Rally.sav
    Puzzle.gb.esv
    Breeze/
      1/
      2/
      3/
```

Breeze creates save and preference folders as needed. The browser hides `/BREEZE/` and `/SAVER/Breeze/`. Put playable games outside those folders. Use extracted files. Keep filenames within 99 bytes, or 96 bytes for emulated games, including the extension. Folder paths can be up to 255 bytes. Some characters take more than one byte.

Keep `/BREEZE/A.DAT` and `B.DAT` together when backing up. They hold alternating copies of your preferences. Copy all of `/SAVER/` to preserve live progress, history, ownership records and save mode files.

## Emulators

Native `.gba` games need no emulator. For other systems, put the bare cartridge executable in **/BREEZE/EMU/** with the exact name below. Breeze supplies no games, emulators or BIOS files. The [emulator reference](EMULATORS.md#building-or-sourcing-an-emulator) links to releases and explains compatible self-builds.

| Game extension | Required files in `/BREEZE/EMU/` | Profiles |
| --- | --- | --- |
| `.gba` | None | All |
| `.nes` | `pocketnes.gba` | All |
| `.gb` and `.gbc` | `jagoombacolor.gba` | All |
| `.gg` and `.sms` | `s8gba.gba` for both systems | S8 and full |
| `.lnx` | `lodjurgba.gba` and your own `lynxboot.img` | Full |

The default source build is the **full** build. B1 and S8 are smaller source build profiles. A game's extension selects its system. Avoid multiboot executables and compilations with games already appended.

- **Sega** uses raw, unheadered games from 8 KiB through 2 MiB with a length divisible by four. If upgrading from T13.2 or T13.3, replace the two player files with the combined S8GBA file.
- **Lynx** requires a single-bank LNX v1 game and the uncompressed 512-byte boot ROM with CRC32 `0D973C9D`. See the [format details](EMULATORS.md#appended-data-formats) for supported sizes.
- **All emulated installs** must fit the game, executable and supporting data together in 32 MiB. Check each emulator's own controls and instructions for saving before you leave a game.

### Check a player on your computer

With Python 3 installed, open the package folder. Substitute your card's drive or mount point and list the files you actually use.

```powershell
python check_emu.py G:/BREEZE/EMU/pocketnes.gba G:/BREEZE/EMU/jagoombacolor.gba
```

From a source checkout use `python preview/check_emu.py` with the same arguments. **Public reference** means the file matches a known checksum. **Header only** means the structure passed for another build. Neither result guarantees a game will work. Use a trusted source.

Breeze stores a copy of the player with each emulated NOR install. Replacing the SD player affects future installs only. To try a new version, [install under a different name](#separate-game-versions) and test with disposable progress. An update does not convert old saves.

## First game

| Select a file on SD | Choose the installation method |
| --- | --- |
| ![SD game list with an installed marker and a favorite star](docs/screens/Library.png) | ![Native game menu with clean install, add-ons and automatic save type](docs/screens/Actions.png) |

1. In Mode A, open **SD**, select a folder with **A**, then select your game with **A**. A small cartridge icon beside an SD title means its filename matches an installed game.
2. For a native GBA game, leave **Save** on **AUTO** and select **Install clean**. For an emulated title, **Install clean** is the only action. Wait for writing and verification to finish.
3. On **NOR**, highlight the installed title and choose **A > Play game**. Press **L** from SD if you need to switch to NOR.
4. Make a recognizable save using the game's own save command. Follow any additional instructions from the emulator. Wait until saving finishes before powering off.
5. Boot into Mode A again. Let the pending backup finish. If prompted, check the game name and approve the backup. With **Auto Save** enabled, Breeze normally does this automatically.
6. Launch again and load the progress you just made. A successful reload is the most useful first test.

If a game is already installed, **A** on the SD file opens a different menu. Choose **Go to game in NOR** to play it. For a different build with the same filename, give the file a unique name on your computer before installing. When available, **Compare with this SD file** checks the existing clean GBA installation without reinstalling it.

### Pending backups

**Auto Save** controls the prompt when you return to Mode A. You still need to save in the game. A pending backup can replace your SD file, so complete it before editing files on a computer.

| Prompt | What to do |
| --- | --- |
| **Back up save?** or **Unclaimed emulator save** | Check the destination name. **A** backs up. Unclaimed emulator saves can prompt even with Auto Save enabled. |
| **Save not replaced** | Press **B** for options, then **A** at **Retry backup?**. Check for card errors, a full card or a wrong-size live file if it repeats. Keep the card inserted while powered on. |
| **Discard unsaved progress?** | **B** returns to backup. **A** clears the pending request and can cost you the only copy of your progress. |
| **Save marker clear failed** | **B** retries clearing the cartridge marker. If it persists, record the error and check the cartridge before playing again. |

A backup can also fail if cartridge data is entirely `00` or entirely `FF` and the existing SD save is nonblank. Preserve both copies while investigating.

## Controls

| Where | Buttons | Effect |
| --- | --- | --- |
| Browser | Up / Down, Left / Right | Move one entry or page through the list |
| Browser | A / B | Open a folder or action menu / go back |
| SD | L / R | Go to NOR / open Setup |
| NOR | R | Return to SD |
| Setup, outside an edit | L / R | Return to the library / open Help |
| Help opened from Setup | L or B | Return to Setup |
| Browser | Start > About Breeze | Open Help directly. L or B returns to the browser. The QR code is for the Air manual |
| Browser | Start | Open the library menu |
| Browser | Select | Toggle the SD artwork panel |
| SD file | Hold L and press Start | Request file deletion. Verify the full path before confirming |
| NOR play menu | Hold L while confirming Play game | Launch with a hard reset |
| Native game with reset installed | L + R + Start | Reset |
| Native game with cheats installed | L + R + Select | Toggle cheats |

In confirmation dialogs read the footer. **B** normally backs out, but in the cheat picker it accepts the selected codes, and in Breeze settings it saves changes. During writes, wait for the completion message.

## Search and organization

| Set the search scope | Check a matching file |
| --- | --- |
| ![Search keyboard with Include subfolders checked](docs/screens/Tree-keyboard.png) | ![Full path of a recursive search result](docs/screens/Tree-path.png) |

- Press **Start > Search / filter / A-Z**. Choose up to 24 letters, digits or spaces using the D-pad and **A**. Use **Backspace** or **Clear** to edit. **Start** searches for part of a title. Leave the field empty to list all matches. **Select** jumps by the highlighted initial.
- **L** cycles systems. On SD, **R** cycles All, Installed and Uninstalled. Installed status uses filenames across folders. Different folders alone cannot separate same-named games.
- To search the entire visible card, start at the SD root. Press **Up** from the top keyboard row, then **A** on **Include subfolders**. Press **Start**. The checkbox stays set until you clear it or restart. A search from a subfolder stays within that branch.
- **B** cancels a scan. Page with **Left/Right**. **Select** shows the full filename in ordinary results or the full path in recursive results. Press **A** for more path text when prompted, then **B** to return. **A** locates the game. Press **B** immediately after locating it to return to the same results. Press **B** again to edit the query.
- **Partial** means some paths could not be scanned. Check path lengths and card readability. Hidden, system and dot entries are excluded. The SD browser counts non-game files toward the limit of 256 folders and 512 files per part. Only supported games appear in search results. Use **Right** at the end or **Left** at the beginning to cross parts. Open **Start > Next SD part** or **Folder limits / parts** to see the part count and skipped names. Press **A** to advance when another part is available or **B** to go back.

### Favorites and display order

**Start > Add favorite** keeps up to eight entries. SD favorites refer to full paths. NOR favorites use installed names. Use **Remove favorite** on a starred item. **Recently played** lists up to ten NOR launches. Opening a favorite or recent entry moves the highlight to the game. If a favorite points to a missing game, you can remove it at the prompt. Add the new path after moving a file.

On NOR, choose **Start > NOR order / move**. Sort by catalog, title, recent play, size or favorites. For manual order, highlight the game first, choose **Move selected game**, then select its new row. Display order has no effect on the physical Mode B boot slot.

## Settings

| Cartridge Setup | Breeze preferences |
| --- | --- |
| ![Setup rows for the clock, add-ons, automatic backups and Mode B](docs/screens/Setup.png) | ![Breeze settings with filename, key repeat, accent, verification, art and startup choices](docs/screens/Options.png) |

### Cartridge settings

From SD, press **R**. Highlight a row with **Up/Down** and press **A** to edit. Move across the fields with **Left/Right**. Move right to **OK** and press **A** to save each row before changing tabs. **B** does not cancel an edit. Check all fields before saving.

| Row | How to use it |
| --- | --- |
| TIME | Change the highlighted date or time field with Up/Down. Breeze calculates the weekday. |
| ADDON | Press A on RESET or CHEAT to toggle it. These choices apply when installing native add-ons. |
| SAVE | Press A to toggle AUTO SAVE. Turn it off if you prefer to confirm normal pending backups. |
| MODE B | Select RUMBLE or LINK with A. This setting does not select a different game or copy its save. |

### Breeze preferences

Choose **Start > Breeze settings** in the browser. Highlight a row and press **A** to cycle its values. **B** or **Save and return** saves changes.

- **File names** offers Original, No extension and Short titles. The last option hides common tags in the list. Disk filenames stay unchanged.
- **Key repeat** offers Relaxed, Normal or Fast. **Accent** offers Lagoon, Mint or Sunrise.
- **Verify writes** reads back newly programmed game data. Keep it enabled. You can also run [NOR checks](#nor-checks) later.
- **Cover art** remembers the browser's Select toggle.
- **Startup** opens Last selection, SD root, NOR games, Favorites or Recent games. Last selection remembers an SD file opened for installation or a NOR game launched. Moving the highlight alone does not update it. Startup never launches a game.

## GBA add-ons

For a first test use **Install clean**. To add reset or cheat controls, enable the relevant options on the **Setup > ADDON** row, save the row, then return to SD.

1. If using cheats, place the matching file at `/CHEAT/Rally.cht` for `Rally.gba`. Breeze checks this name before the game ID database in `/CHEAT/GameID2cht.bin` and files in `/CHEAT/Eng/`. Match the game's region and revision.
2. Open the game on SD. With **CHEAT** enabled and a matching file present, open **CHEAT**. Move with **Up/Down** or page with **Left/Right**. Press **A** to toggle a code. Selecting another option in the same group clears the previous choice. Press **B** to accept. A disabled row means you should check Setup.
3. Select **Install + add-ons**. If Breeze asks for a clean install, it could not safely apply the add-on. Use **Install clean**.
4. Launch from NOR and try the [in-game shortcuts](#controls). To change installed add-ons, back up progress and reinstall. Changing Setup alone leaves existing installations unchanged.

### Native save type

In the SD install menu highlight **Save** and press **Left/Right**. Use **AUTO** unless you know the title needs a specific type. Breeze stores a manual choice in `/SAVER/`, for example `Rally.mde`. The installed game keeps its save mode until you reinstall it. Check the save type before reusing an existing file.

| Menu choice | Expected size |
| --- | ---: |
| SRAM | 32,768 bytes |
| EEPROM8K | 8,192 bytes |
| EEPROM512 | 512 bytes |
| FLASH64 | 65,536 bytes |
| FLASH128 | 131,072 bytes |

**AUTO** looks up the GBA game code. An unknown code falls back to 65,536 bytes at launch. This fallback does not establish the correct size for a restore or manual FRAM transfer. If the installed mode specifies no save, restore and manual transfers are unavailable.

Preserve an unexpected file before investigating a mismatch. Padding or trimming a file can destroy progress. Emulated saves use a separate 65,536-byte format. A native 64 KiB file and an emulator file of equal length are not interchangeable.

## Cover art

![SD list with the cover art panel open](docs/screens/Artwork.png)

On SD highlight a native GBA file and press **Select**. Breeze looks up artwork by the four-character game ID in the ROM header. For ID `ABCD`, use `/IMGS/A/B/ABCD.bmp`. A dot in either of the first two positions skips that directory level.

Use a 120 × 80 uncompressed 16-bit BMP in the Air layout, with a 54-byte header and red in the low five bits. Both top-down and bottom-up images work. If the fallback image appears, check the game ID, path and pixel format. Two hacks with the same ID share artwork even when they have separate saves.

## Restore save

| Library menu | Automatic backups |
| --- | --- |
| ![Library menu with Restore save](docs/screens/Quick.png) | ![Three automatic backups with file sizes](docs/screens/Restore.png) |

Breeze keeps up to three generations of previous SD saves. Only changed saves rotate. Backup 1 is the newest. When all three slots are full, the next rotation drops backup 3. The current game save is separate from these three files. A new game may show three empty slots until its first changed save is backed up.

1. Finish pending backups and copy the entire `SAVER` directory to your computer before restoring.
2. Highlight the exact game on NOR and choose **Start > Restore save**. You can also select the matching game on SD. The option is unavailable on a folder or an empty list.
3. Use **Up/Down** to choose a backup. Check its byte count. The screen shows sample sizes in this guide. Use the [save type table](#native-save-type) for your game. Press **A** to review or **B** to cancel. An empty or incompatible slot cannot be restored.
4. Check the displayed filename and any warnings. Breeze asks before restoring blank data, changing sizes or accepting an unverified GBA size. Cancel if you cannot identify the correct game.
5. Confirm and wait for the result. A changed live save normally moves to slot 1. A displaced file of a different size is kept in Interrupted. Launch normally and load the restored progress to verify it.

An uninstalled GBA file on SD has no installed save mode to check against. A restore replaces the live SD file and leaves cartridge memory unchanged. To use it in Mode B, first preserve any cartridge progress and review [the directions below](#mode-b).

### Save paths and older cards

| Location | Contents |
| --- | --- |
| `/SAVER/Rally.sav` | Native `Rally.gba` progress |
| `/SAVER/Puzzle.gb.esv` | Emulated `Puzzle.gb` progress, including the system extension |
| `/SAVER/Breeze/1/` through `3/` | Automatic history |
| `/SAVER/Breeze/Owners/` | Ownership records for emulator saves |
| `/SAVER/Breeze/New/`, `Previous/` and `Interrupted/` | Staged writes, displaced files and interrupted operations |

If the live file is missing, preserve all of these folders before retrying. A file in New can be incomplete. Breeze can recover a missing live file from Previous or slot 1. If only an older generation remains, select it with **Restore save**. Approve **Assign save and backups?** only for the exact game. See [legacy migration](EMULATORS.md#save-migration-and-recovery) for older shared emulator saves.

## Separate game versions

`/Games/Original/Rally.gba` and `/Games/Hack/Rally.gba` both map to `Rally.sav`. Give the second SD file a unique name such as `Rally Hack.gba` before installing it. Its save will be `Rally Hack.sav`. Renaming the source on SD leaves existing NOR entries and save files unchanged.

If you previously installed a game under an alternate title in T15.6, use that installed name when locating its progress. Keep the same title and extension on SD if reinstalling it.

## Computer backups

Finish the pending backup in Mode A, wait for all writes to finish and power off. Copy the complete card to a dated folder on your computer. Include `SAVER`, `BREEZE` and your game sources. Verify the copy before changing the card. Keep a separate copy for each playthrough you want to retain.

When moving to another card, preserve any existing files on the destination first. Keep the same filenames and directory layout. To bring back one known-good raw save from a computer or T15.6 export, follow these steps.

1. Confirm the game, revision, save type and exact byte count. Emulator save states and desktop emulator files may have different formats.
2. Resolve pending backups and preserve any Mode B progress first. With power off, keep a separate copy of the current card, including the live save and its history.
3. Copy the chosen save to the exact [live path](#save-paths-and-older-cards) under `/SAVER/`. Retain the system extension for emulated titles. Leave ownership files and automatic backups intact. Computer replacements bypass Breeze's backup rotation.
4. Safely eject the card and start in Mode A. If an unexpected backup prompt appears, check its destination before approving anything. Load the game and verify the restored progress. Keep both computer copies until you have checked a full save and reload cycle.

## Mode B

**Back up progress made in Mode B before launching any game in Mode A.** A normal launch can load an SD save or create and load a blank one. The extra blank-file confirmation applies only to manual loads.

Mode B boots the game at the first physical NOR address directly. Change modes only with the console off. Only the game in the first physical NOR slot can offer FRAM transfers. Sorting the library does not change that assignment. T15.7 has no Mode B badge.

To transfer a save, switch to Mode A with the console off. Resolve pending backups, then highlight the installed game on NOR and press **A**. The presence of the two actions below identifies a first-slot game with save support. It cannot tell you which game last wrote to memory.

![NOR library with installed games](docs/screens/NOR.png)

| Goal | Choose | Destination |
| --- | --- | --- |
| Keep progress made on the cartridge | **Back up FRAM** | Live SD save |
| Use the SD playthrough on the cartridge | **Load save to FRAM** | Cartridge save memory |

**Check the direction and filename before pressing A.** These actions have no comparison screen or separate safety copy. Loading from SD replaces the cartridge's working progress. If you do not know whose progress is in memory, press **B** to cancel. Keep an independent computer backup of the SD file before transferring.

- If **SD save is blank** appears, the entire file is zero or FF. Press **B** to keep cartridge progress. Confirm only if you intend to erase that progress. This extra prompt applies to manual loads.
- **Unknown save type** blocks transfers in both directions. Preserve your files and verify the correct save type for the title before reinstalling. SD backup restoration still asks you to confirm an unverified size. Games configured without saves hide the FRAM actions.
- If only slot 2 or 3 survives, **Back up FRAM** can create the missing live file and leave both older slots in place. If you need the older progress instead, use **Start > Restore save** before launching or loading from SD.

Wait for **Save backed up** or **Save loaded**. To play the loaded save directly, power off, switch to Mode B and power on. After playing, save in-game, power off and return to Mode A for **Back up FRAM**. Before removing the first game or formatting NOR, back up cartridge progress and verify the SD copy. To change the Mode B game, free the first physical slot and install the desired game into that gap if it fits. Check for the FRAM actions on the intended game. An existing installation elsewhere does not move when a gap opens.

## Storage and removal

![Storage screen showing total free space and largest gap](docs/screens/Storage.png)

Select **Start > NOR storage**. The Air has 120 MiB of game space and up to 64 entries. Each installation needs a continuous gap in 256 KiB allocation units, including padding, emulator and any add-ons. For example, a 16 MiB installation cannot fit when 20 MiB is free but the largest gap is 12 MiB.

| Action | What it affects |
| --- | --- |
| SD file > L + Start | Deletes the selected source file after confirmation. Keep a computer copy for reinstalling. |
| NOR game > A > Remove game | Removes that installation and opens a gap. Preserve Mode B progress first. SD game files and saves remain. |
| NOR game > A > Format NOR | Removes all NOR games. Confirm the first warning, then hold Select and press Start at the erase prompt. Press B to cancel before erasing. Use only for an intentional erase. |

To free space, first check **Largest gap** and the game count. Remove only backed-up installs you can replace. Sorting cannot join gaps. Formatting NOR cannot fix a missing SD save.

## NOR checks

![NOR read check showing coverage, map colors and report controls](docs/screens/ReadMap.png)

- **One game** — Highlight a NOR entry and choose **A > Check reads**.
- **All games** — Choose **Start > NOR storage**, then **A** when **Check all** appears.
- **Against a source file** — On SD, select a uniquely matching clean native GBA file, press **A** and choose **Compare with this SD file**. Confirm the full path. Patched add-ons and emulated installations use installed checksums instead.
- **Results** — **B** cancels a scan. **A** switches between map and details. **Left/Right** changes games in details. **Start** exports a confirmed report to the first unused `/BREEZE/NOR001.TXT` through `NOR999.TXT`. **B** leaves the results.

Each cell covers 128 KiB. Breeze reads each tested page twice and retries a flagged page once. Scans leave installed games and saves alone.

| Result | Interpretation |
| --- | --- |
| Matches install CRC | The page agrees with the checksum recorded at installation. |
| Reads consistent | Repeat reads agreed. Older games can lack reference data, so stable errors may go undetected. |
| Matches prepared SD file | The clean installation matches the selected source after preparation and padding. |
| Reads differed | Read attempts returned different bytes. Record the address and repeat the check. |
| CRC mismatch | The stored data differs from a reference. Confirm the filename, revision and source before drawing conclusions. |
| Gold / red / untested | One flagged attempt / two flagged attempts / no result, including free space or an incomplete scan. |

If a problem repeats, preserve your saves and original game file. Save the report, note the address and review [the diagnostic reference](EMULATORS.md#checking-installed-games). A flagged page alone does not prove hardware failure.

### Catalog errors

If NOR shows an error instead of a game list, keep Mode B off. Back up the card before choosing **Start > NOR storage > Repair NOR catalog**. Repair checks the directory copies and game headers. It can synchronize a stale first-slot setting. **Unclaimed NOR pages** means an allocation exists that the directory cannot explain. Preserve the card and record the message if repair cannot account for it.

**Erase all NOR games** is destructive. It is separate from repair. If an intentional erase was interrupted after clearing the directory, the empty NOR storage screen can offer **A** to retry the erase. This completes deletion.

## Troubleshooting

| Symptom | First steps |
| --- | --- |
| Update did not start | Confirm Air FW5, Mode A, an extracted `ezairkernel.bin` at the card root and R held while powering on. Check for a doubled extension. |
| Game missing from search | Clear text and filters. Check the starting folder, Include subfolders, part number, supported extension and name length. |
| Already installed, but the wrong game appears | Inspect both paths. Give the other revision a separate installation name. |
| Emulator missing or rejected | Check `/BREEZE/EMU/`, exact names, profile and extracted files. Run the checker on the card copy. |
| Black screen or wrong title | Recheck the game revision and player. Try a clean install or a known working player under a fresh name. |
| Add-ons disabled or unavailable | Save the Setup row, check the cheat file and reinstall. Choose clean if a patch cannot be applied. |
| Save size mismatch or blank save | Preserve the card and verify the save type and filename. Review **Start > Restore save**. |
| FRAM actions missing | Select the first physical NOR game and check whether it supports saves. Moving a row cannot enable FRAM transfers. |
| Save operation failed | Preserve the files in New, Previous and Interrupted. Check card space, readability and save length. |
| **Save mode file error** | Back up `/SAVER/` and check the matching `.mde` file for damage or a filename conflict. Keep the `.sav` file intact. |
| **Settings write failed** | Recheck the cartridge Setup row. This error concerns cartridge settings. |
| Preferences not saved | Check write protection, free space and the `BREEZE` folder. Breeze restores the previous choices after a failed write. |
| SD read or NOR program failure | Photograph the operation, address and progress before pressing B. Preserve the source and saves. Keep verification enabled. Check for repeated offsets. |

For more messages see [error details](EMULATORS.md#troubleshooting). When reporting a problem, include the build and firmware from Help, game extension, save type, install method, last successful step and exact error. Remove private filenames from reports and leave games, BIOS files and personal saves out of public posts.

## Rollback

1. Finish pending backups. Preserve newer progress separately. Copy the whole card to a separate folder on your computer.
2. Use a known working FW5-compatible kernel from your backup. Avoid the withdrawn T1 build, which has a NOR directory buffer overrun. Follow the same Mode A procedure under [Installation](#installation) with its `ezairkernel.bin`.
3. Follow the older version's emulator requirements. For a player rollback, replace the SD player and reinstall the affected game. Preserve cartridge progress before removing an installation. Keep the original save and test compatibility under another name first.
4. If the older version cannot read preferences, restore its matching pair of `/BREEZE/A.DAT` and `B.DAT` with power off. Keep the newer files separately.
5. Check the version in Help, inspect the library and reload a disposable save. Older kernels may lose newer NOR checksum records when changing the catalog. Keep the independent backup until everything is verified.
