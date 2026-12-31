# Breeze third-party notices

Keep this file with `LICENSE` and `Terminus-OFL.txt` when distributing a
Breeze kernel package. The build references below identify the dependencies
used for Breeze T15.7. Older builds have their own component versions.

## EZ-FLASH Air kernel

Breeze contributors modified the [EZ-FLASH team's Air 1.06 kernel](https://github.com/ezflash-team/ezairkernel/tree/ceab997cce40f87d99e03dd807818520c577b00a).
Changes include the browser, library search, save recovery, NOR diagnostics,
add-ons and external emulator loading. See the [Apache License 2.0](LICENSE)
and the modification notices in the affected files. The original kernel
and Breeze changes retain their applicable notices. Third-party components
keep their own license terms.

## devkitPro

Breeze uses libgba and is based in part on the work of
[devkitPro](https://devkitpro.org/).

- [libgba source](https://github.com/devkitPro/libgba/tree/f0e44ce9ed57e1d21f148443223408fddeacfb9d)
  provides input, interrupt and system routines. See the
  [libgba license agreement](https://github.com/devkitPro/libgba/blob/f0e44ce9ed57e1d21f148443223408fddeacfb9d/libgba_license.txt)
  for the GNU Library General Public License and the libgba exceptions.
- The kernel includes startup code from `gba_crt0.s`. Its source is
  available under the [Mozilla Public License 2.0](https://www.mozilla.org/MPL/2.0/).
  [Download the exact startup source](https://raw.githubusercontent.com/devkitPro/devkitarm-crtls/1c0c10257c44bbb5a433453bb6bba91582825492/gba_crt0.s)
  or [browse the source tree and linker script](https://github.com/devkitPro/devkitarm-crtls/tree/1c0c10257c44bbb5a433453bb6bba91582825492).
- The packaging script credits the GBA boot header field to
  [gba-tools, src/gbafix.c](https://github.com/devkitPro/gba-tools/blob/master/src/gbafix.c).

## FatFs

FatFs R0.16, copyright (C) 2025, ChaN. The source under `source/ff16/`
retains the FatFs copyright, redistribution condition and disclaimer.
Breeze changed `ff.c` to report failure when updating the second FAT copy.
Keep the original notices and disclaimers with redistributed source files.

## Terminus font

Terminus 6x12, copyright (C) 2018 Dimitar Toshkov Zhekov. Breeze uses
a Latin subset of `ter-u12n.bdf` in `source/latin6x12.h`. The font is
distributed under the [SIL Open Font License 1.1](Terminus-OFL.txt).

## Emulator and firmware history

Current kernel packages load compatible emulators from the user's card.
Emulators, BIOS files and games are supplied separately. The repository
also preserves older work for reference. Historical previews, kernel
images and releases through T7 can contain PocketNES and Jagoomba Color.
Earlier upstream revisions include FPGA firmware. This notice does not
grant redistribution rights for those components. Check the exact version
and its terms before reusing historical material.
