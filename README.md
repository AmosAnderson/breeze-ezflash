# Breeze for EZ-FLASH Air

**Breeze 0.13.1 / T13.1** is an experimental kernel for cartridges already on
FW5. Hardware testing is pending. The package contains no FPGA update.

T13.1 is a prerelease. Before upgrading, finish pending backups and
back up the entire card, including `SAVER` and `BREEZE`, to a computer. Read the
[save migration and recovery guide](EMULATORS.md#save-migration-and-recovery).

[Download T13.1 kernel](https://github.com/AmosAnderson/breeze-ezflash/releases/download/v0.13.1/ezairkernel.bin) | [Kernel ZIP](https://github.com/AmosAnderson/breeze-ezflash/releases/download/v0.13.1/Breeze-0.13.1-T13.1.zip) | [Release notes and checksums](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.13.1)

Use `ezairkernel.bin` on Air FW5. The optional ZIP includes the same kernel,
the setup guide, checker, checksum and notices. Obtain emulators separately.

## T13.1 library controls

Press **Start** on SD or NOR and choose **Search / filter / A-Z**.

- Use the D-pad and **A** to type up to 24 letters, digits or spaces.
  **L** cycles systems. On SD, **R** cycles All, Installed and Uninstalled.
  Installed status uses the same filename comparison as the SD browser.
- Press **Start** for a partial title search, or leave the text empty for
  all matches. **Select** uses just the highlighted letter or digit as the
  first character. Both searches respect the filters.
- SD search scans every part of the current folder in directory order.
  It skips subfolders, hidden files, unsupported extensions and names over
  99 bytes. NOR results follow the current display order. Left and Right
  page through results. **B** cancels a scan or returns to editing.
  Long results scroll. Press **Select** for the full filename and **B**
  to return. **A** locates the exact NOR slot or the original SD path in
  the browser. Each tab remembers its query until reset.
- On NOR, highlight a game and open **Start > NOR order / move**. Choose a
  sort or **Move selected game** and pick the desired final row. A move
  saves the displayed order as Manual. New titles follow the saved rows.
  Favorites first uses NOR favorites. Sorting leaves the physical games,
  saves and Mode B boot slot in place.
- In **Start > Breeze settings > Startup**, press **A** to cycle Last
  selection (default), SD root, NOR games, Favorites and Recent games.
  Exit with **B** or Save and return. Startup never launches a game.

T13.1 reads T12 and T13 settings. Older builds cannot read new preferences.
If T13 had two games with the same order identifier, their original relative
order is unavailable. Move a game once to save the new, more precise order.
A failed settings write restores the previous choices in memory.
For rollback, back up both existing preference files in /BREEZE (A.DAT
and B.DAT) along with your SAVER directory before upgrading.

## Bring your own emulators

The default T13.1 kernel accepts compatible cartridge builds without
per-version approval. Supply only the files you need in `/BREEZE/EMU/`.
Breeze installs a copy with each game in NOR. Existing installations and
native GBA games need no emulator files on the card.

| Games | File | GBA code |
| --- | --- | --- |
| NES | `pocketnes.gba` | PNES |
| Game Boy and Game Boy Color | `jagoombacolor.gba` | GMBC |
| Game Gear and Master System | `s8gba.gba` | S8GE |
| Atari Lynx | `lodjurgba.gba` plus your own `lynxboot.img` | LODE |

Use trusted builds. Header validation cannot establish compatibility
or authenticity. The Lynx BIOS check remains mandatory. Only two known
legacy PocketNES builds receive an RTC patch.

- [Set up the card, switch builds and protect saves](EMULATORS.md)
- [Check a build and review the exact header rules](EMULATORS.md#check-before-installing)
- [Game and BIOS append formats](EMULATORS.md#appended-data-formats)
- [Build T13.1 and run the tests](preview/README.md)
- [How Breeze writes games to NOR](preview/README.md#external-emulator-loader)
- [Version history and changelog](CHANGELOG.md)

Run `python preview/package.py` from the repository root with the
[local dependencies](preview/README.md#build-and-run-the-standard-tests)
installed. Use `build/Breeze-0.13.1-T13.1/ezairkernel.bin` for the FW5 update.
The older T7 download below still uses embedded emulators.

## Previous release

**Breeze 0.7 / T7** targets Air FW5. Emulator checks passed. Physical testing is pending.

[Download T7 prerelease](https://github.com/AmosAnderson/breeze-ezflash/releases/download/v0.7/Breeze-0.7-T7.zip) | [Changes and test plan](release/Breeze-0.7-T7/RELEASE.md) | [Setup and rollback](release/Breeze-0.7-T7/INSTALL.txt) | [T6.2 backup](https://github.com/AmosAnderson/breeze-ezflash/releases/download/v0.6.2/Breeze-0.6.2-T6.2.zip)

On [GitHub Releases](https://github.com/AmosAnderson/breeze-ezflash/releases), choose the attached Breeze ZIP for your version. The source archives omit the packaged kernel.

For T7 builds, use the instructions in the v0.7 source tree.
The original vendor instructions below omit the Breeze artwork.

![Lagoon, Mint and Sunrise in the T7 preview](preview/Accents-T7.png)

## Original EZ-FLASH Air kernel notes

### How to build 

    1.We use devkitARM_r53, you can use the current version or newer.
    2.Set the following environment variables in system, or modify the value in build.bat, based on your installation path
 
        PATH,DEVKITARM,DEVKITPRO,LIBGBA

    3.Double click on build.bat under winodws. If it goes well, you will get ezairkernel.gba
    4.Double click on  Link_kernel_image.exe link the ezairkernel.gba and image.bin to ezairkernel.bin, that is the Air kernel upgrade file
