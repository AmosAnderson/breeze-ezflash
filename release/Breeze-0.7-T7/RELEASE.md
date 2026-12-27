# Breeze 0.7 / T7

**EZ-FLASH Air FW5 ? 27 December 2026 ? Hardware testing pending**

T7 combines the T6.2 interface with the fixes from `breeze-review`.
Read [INSTALL.txt](INSTALL.txt) for the update procedure, controls, save
recovery and rollback. Keep a copy of T6.2 and a full card backup on your PC.
Only `ezairkernel.bin` goes on the card.

## Changes since T6.2

| Area | What changed |
| --- | --- |
| Saves | A failed first save can leave a partial file. T7 keeps it in `/SAVER/Breeze/Interrupted/` so the next attempt can proceed. It checks pending filenames and reports failed writes to the second FAT copy. |
| Rotation | The active save and three previous versions keep their existing paths. Only changed data rotates. Slot 1 is newest. |
| NOR | Before installing cheats or reset support, T7 checks that the patch fits, including any extra 128 KiB page. ?Add-on won't fit? means you can try a clean install without add-ons. Fragmented files skip an unnecessary installation check. |
| Cheats | The new reader handles LF line endings and checks group and selection limits. A combined selection can request up to 960 byte writes. Reduce the selection if it exceeds the limit. |
| Manual save type | T7 creates the SAVER folder when needed and checks that the per-game .mde file was written and closed successfully. |
| Library | A missing favorite path no longer opens a same-named game at the card root. |
| Settings | Changing another setting preserves Mode B. The clock editor limits days to the selected month and accounts for leap years. |

## First cartridge test

1. Verify the extracted binary. In PowerShell, run `Get-FileHash .\ezairkernel.bin -Algorithm SHA256` and compare it with [SHA256.txt](SHA256.txt).
2. Follow [INSTALL.txt](INSTALL.txt). Confirm **Breeze 0.7 / T7** and **FW5** in Help. Check artwork and your saved accent.
3. Compare the NOR list with T6.2 before writing anything. Stop on missing entries or a map error. Avoid formatting NOR.
4. Use a game with disposable progress and a unique filename. Save twice in separate sessions, letting Breeze finish each backup. Restore slot 1, relaunch in Mode A and check the earlier progress. Restore slot 1 again to return to the later save.
5. Verify that changing another setting preserves Mode B. Check February in a non-leap year. Restore your original clock and settings.
6. Test a clean install before trying reset support or one small cheat on a spare game. Record the title, save type, selected codes and exact message if anything fails.

## Validation and limits

The mGBA tests passed 59 save and mode-file checks, 45 cheat checks,
12 NOR directory cases plus patch placement checks, and 17 artwork and
preference cases. The UI run captured 16 screens and checked the clock
and Mode B. Pixel comparisons passed on ten screens for each of Lagoon,
Mint and Sunrise. The packaged kernel showed the T7 splash and the expected
SD card error in mGBA without Air hardware.

Real flash timing, power loss, Mode B FRAM transfers and in-game cheat
behavior still need cartridge testing. Keep power stable. NOR directory
and allocation updates are separate writes. Some hardware waits have no
timeout. A truncated save aligned to 512 bytes can still be accepted.
Games with the same save filename share progress even in different folders.
