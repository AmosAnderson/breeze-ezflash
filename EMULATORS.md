# External emulators on Breeze 0.10 / T10

**T10 accepts compatible builds from any source.** There is no per-build
approval step. The default T10 kernel supports all six systems below. Earlier
T8 kernels, including Lynx B2, still check specific binaries. Check Help
before trying a different build.

Breeze reads the emulator during **installation from SD** and writes it
with the game to NOR. Each install keeps that copy. Changing a file on SD
does not change games already in NOR. Native GBA games need no emulator.

## Card layout

Create `/BREEZE/EMU/` on the microSD and copy just the files you need.
The game extension selects a fixed filename and a four-byte GBA game code.
Keep games in normal folders outside the hidden `BREEZE` directory.

| System | Game | Filename in /BREEZE/EMU/ | Required game code | Example save in /SAVER |
| --- | --- | --- | --- | --- |
| NES | `Example.nes` | `pocketnes.gba` | `PNES` | `Example.nes.esv` |
| Game Boy | `Example.gb` | `jagoombacolor.gba` | `GMBC` | `Example.gb.esv` |
| Game Boy Color | `Example.gbc` | `jagoombacolor.gba` | `GMBC` | `Example.gbc.esv` |
| Game Gear | `Example.gg` | `s8gba.gba` | `S8GE` | `Example.gg.esv` |
| Master System | `Example.sms` | `s8gba.gba` | `S8GE` | `Example.sms.esv` |
| Atari Lynx | `Example.lnx` | `lodjurgba.gba` | `LODE` | `Example.lnx.esv` |

Lynx also requires your own `/BREEZE/EMU/lynxboot.img`. Keep the spelling
`jagoombacolor.gba` even if your source directory uses another name.
Use extracted files. Limit emulator game filenames to 96 bytes including
the extension. Use unique filenames across folders.

## Save migration and recovery

Finish pending backups in the old kernel and copy all of `/SAVER` to
a computer first. On first launch with an older shared `Example.esv`,
confirm the copy only for a game that owns that save. Press B to decline,
then A to start fresh or B again to cancel. T10 preserves the original
and its old backup slots. New history uses the full ROM name with
`.esv` appended. To bring over an older backup, copy the corresponding
file in `/SAVER/Breeze/1`, `2` or `3` to its new name before using
Restore save. Keep any existing destination safe. An older kernel still
looks for the shared name and will not see newer progress automatically.
Shorten and reinstall any older GB, GBC or NES title over 96 bytes.
If renaming the game, copy its matching save under the new name as well.

Emulators expect 65536-byte saves. GBA sizes follow the selected protocol.
Unknown homebrew defaults to 64 KiB. No-save mode leaves files alone.
For a mismatch, cancel and check the selected mode. Reinstall with the
correct mode or restore a matching backup. Breeze never silently resizes
a save. Explicitly restoring a blank slot requires confirmation.

On a catalog error use **Start > NOR storage > Repair NOR catalog**.
Breeze checks directory ranges, conflicting allocations and game headers
before repairing. A failed repair can mean both copies are damaged.
**Erase all NOR games** is destructive and requires separate confirmation.
Keep your SD originals. Do not switch to Mode B until repair completes.
After changing reset or cheat options, reinstall affected games with
add-ons. Use a clean install if there is no safe space for the handler.

## Installing and updating

1. Use an EZ-FLASH Air already on **FW5**. T10 does not update the FPGA.
   Finish any pending save backup on your current kernel. Back up the
   card, especially `SAVER`, and keep a working kernel on your computer.
2. For a kernel upgrade, copy `ezairkernel.bin` to the microSD root.
   The default local package is `build/Breeze-0.10-T10/`. With power off,
   insert the card in Mode A. Hold **R** during power-on, confirm with
   **A**, keep power stable and follow the completion prompt. Check Help
   for **Breeze 0.10 / T10** and **FW5**. Skip this step for later emulator swaps.
3. Put a trusted, standalone GBA cartridge build at the path above.
   Do not use ZIPs, multiboot builds, or compilations with games or BIOS
   data already appended. Keep **Verify writes** enabled in Breeze settings.
4. Select a game on **SD**, press **A** and confirm. Select the installed
   entry on **NOR** and choose **Play game**. Test controls, sound, saves
   and reloading after a power cycle with a disposable save first.

### Switching builds

Power off and replace just the emulator file on SD. To compare two builds,
install a copy of the game under a new base name. For example, `Test A.gb`
and `Test B.gb` have separate saves. Changing a folder alone does not
isolate a save. NES, GB and GBC now use separate save names.

To reuse a name, finish pending backups, copy `SAVER` to your computer,
remove only that NOR game and reinstall it from SD. Avoid **Format NOR**.
Changing emulator versions does not convert old saves or save states.
For rollback, restore the previous emulator and reinstall affected games.
To restore an older kernel, repeat the Mode A procedure with its update
and use emulators that version accepts.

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
source root, for example, run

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

### What T10 checks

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
  with `FF` padding in the last partial block. The limit is 64 NOR entries.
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

Append one 64-byte record followed by the unheadered game. Raw games must
be 8 KiB through 2 MiB and divisible by four. The extension controls mode,
even when a `.sms` file is in a Game Gear folder. SG-1000 is excluded.

The record begins with ASCII `SMS` and byte `1A`. Byte offset 4 holds a
32-bit game length. Byte 8 is 4 for Game Gear or 0 for Master System.
The 32-byte title begins at decimal offset 32. It contains up to 31
filename bytes followed by zero padding. Nonprintable and non-ASCII bytes
become underscores. All other fields are zero.

With Breeze S8GBA B1, use B and A for buttons 1 and 2. Start is Game Gear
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

Breeze LodjurGBA B2 shows animated dots until the display gains contrast,
the menu opens or roughly 30 seconds pass. The dots follow the display
clock. Use **L+R** for the menu, **A** to select and **B** to return.
The save can hold emulator settings. Lynx EEPROM saves are unsupported.

## Troubleshooting

| Message or symptom | What to do |
| --- | --- |
| **Emulator missing** | Check the displayed path, doubled extensions and nested folders. Extract the executable first. |
| **Check emulator file** | Run the checker. Check game code, alignment, header and readability. If it passes locally, recheck the copy on SD. |
| **Check emulator version** | Check Help. T8 and earlier profiles use the older per-build rules. |
| **Missing Lynx BIOS** or **Check Lynx BIOS** | Check the path, length and CRC32 of the uncompressed boot ROM. |
| **Unsupported Lynx ROM** or **Check Sega ROM** | Check the raw game against the format limits above. |
| **Shorten game filename** | Use at most 96 bytes including extension for any emulated game. |
| **Image too large** | The game, executable and any records or BIOS must fit together in 32 MiB. |
| **Already installed** | Play the existing entry or use a unique game name for testing. |
| NOR storage screen | Check **Largest gap** and the 64-entry limit. Free SD space is separate. |
| **Verify failed** or **NOR or SD error** | Check media, file readability and filename. Keep verification enabled, back up the card and investigate repeated errors. |
| Black screen or wrong game | Check the append format and emulator source. Try a known working build under a new game name. Header checks can pass a multiboot image, an already populated cart, or a build with a damaged body. |

## Reference files

These SHA-256 values identify specific examples. Other builds can pass T10.

| Example | SHA-256 |
| --- | --- |
| PocketNES B1 | `2cf8f9038b456babeea0fed317814e39be17cc8aa22acb4927c93c0e30b0e194` |
| Jagoomba Color B1 | `5255b6b2db1184e2fc88ddb90429d00c3f0ae6d995e00b912841b0ae6a5bf29a` |
| S8GBA B1 | `a3359d98510b7b83c030e373eaf22250a38712c5ffc86c0033a6f4a135b6e657` |
| LodjurGBA B1 | `0e764e66bcdf947116cf0be108ef50f8db7d028d1fd4971ed6e0b177630be638` |
| LodjurGBA B2 | `50daea589910c721f76ca2a2ac596ba5687a79e39fb6287371b94f385c743c43` |
| PocketNES 2020 | `86eb6e690b0ff4ab089a6cb78b0bf7cab1f4e96dd8e62df2ae9325582c3673e2` |
| PocketNES 2013 | `81e24ba79ebca4a4b874fc30cd201822e8b0655f36d20187c3828288f1d8ed7a` |
| Jagoomba Color v0.5 | `fc78a8ede153ec5f9ff17e81b63597f29aeb5c26ead4a1cc268482b7ad4a91e0` |

## Distribution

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
