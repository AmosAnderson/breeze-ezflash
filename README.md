# Breeze for EZ-FLASH Air

**Breeze 0.10 / T10** is an experimental kernel for cartridges already on
FW5. Hardware testing is pending. The package contains no FPGA update.

T10 is a local test build. Before upgrading, finish pending backups and
copy the entire `SAVER` directory to a computer. Read the
[save migration and recovery guide](EMULATORS.md#save-migration-and-recovery).

[Download the previous T9 prerelease](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.9).
Use `ezairkernel.bin` on Air FW5. The optional ZIP includes the same kernel,
the setup guide, checker, checksum and notices. Obtain emulators separately.

## Bring your own emulators

The default T10 kernel accepts compatible cartridge builds without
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
- [Build T10 and run the tests](preview/README.md)
- [How Breeze writes games to NOR](preview/README.md#external-emulator-loader)
- [Version history and changelog](CHANGELOG.md)

Run `python preview/package.py` from the repository root with the
[local dependencies](preview/README.md#build-and-run-the-standard-tests)
installed. Use `build/Breeze-0.10-T10/ezairkernel.bin` for the FW5 update.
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
