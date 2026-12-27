# Breeze T6 code review

The line numbers below refer to the hardware-tested T6 commit `c0c18b4`.
The review covered SD browsing, graphics, save handling, NOR installation,
add-ons, cheat selection and settings. It did not test physical flash timing,
Mode B on a cartridge, or recovery from cutting power.

## Fixed in the T6.1 update

- **High | Mode B save ownership.** In `ezkernelnew.c` lines 829-868 the
  first visible game always got the FRAM commands. After removing the first
  physical game, backing up FRAM could put its bytes in another game's save.
  Both the menu and the operation now check the selected physical page.
  The cartridge cannot identify whose bytes remain after reusing a page.
  Check the destination name and back up SAVER before a manual transfer.
- **High | State carried across games.** In `ezkernelnew.c` lines 1008-1168
  an install could reuse the last cheat selection or game ID on a failed
  header read. Opening an SD action menu clears the selection. The installer
  requires all four GBA ID bytes. Artwork lookup uses its own ID buffer.
- **Visible regression | SD artwork.** In `ezkernelnew.c` lines 608-622,
  T6 compared a single height byte with 80. The Air pack uses signed -80
  (top down), whose first byte is 176. T6.1 validates the complete fields,
  preserves the Air color order and reverses rows for positive-height
  images. It accepts mixed-case IDs and the dot directory in `1.42`.
  In `breeze.c` the idle redraw of the third row also crossed the top of
  the artwork by two lines. The rows now stop above the panel.

## Additional findings in T6 and T6.1

Candidate changes are on the local `breeze-review` branch. They are separate
from this flash file. Use clean installs and keep a PC backup of SAVER
while testing. These findings do not establish that any existing save or
installed game has been damaged.

| Priority | Finding and effect | T6 source |
| --- | --- | --- |
| High | An add-on install can calculate an invalid patch position near a 128 KiB page boundary or the 32 MiB limit. A short or failed tail read can leave a stale position. A game can branch into an unwritten page. | `GBApatch.c` 42-51, 255-300, 412-417 and `NORflash_OP.c` 332-449 |
| High | The cheat menu can scan beyond the last group, exceed the space reserved for decoded codes, or lose the last digit of LF-only lines. Avoid oversized lists and selections. | `showcht.c` 232-314, 404-461, 608-638, 973-1013 |
| High | A failed first save write can leave an orphan under `/SAVER/Breeze/New` that blocks retries. A mirrored FAT write error can also go unreported. Preserve the card contents on failure. | `breeze_save.c` 82-124 and `ff16/ff.c` 1068 |
| Medium | Saving a manual save type on a fresh card can fail when SAVER is absent. Write and close errors can be lost. A heavily fragmented game can also fail the unused preflight table check. | `GBApatch.c` 574-608 and `ezkernelnew.c` 332-345, 1187-1201 |
| Medium | A missing favorite folder can select a same-named root entry. Saving another setting can revert Mode B, and the clock editor can accept impossible dates. | `breeze.c` 366-402 and `setwindow.c` 366, 434, 516, 564 |

The experimental parser indexed all 1,460 local English and named cheat
files. Of 77,326 options checked individually, 77,209 decoded and 117
were rejected for size or unsupported or malformed input. Avoid
`0801.cht` and `0802.cht` on T6 and T6.1. Each contains a single option
with 2,112 byte writes, too many for an 8 KiB patch. The experimental
parser limits selections to 960 byte writes. Parsing does not verify
in-game behavior.

## Remaining limitations

- NOR block verification checks the game payload. The directory and
  allocation map are written separately. Power loss can leave a mismatch.
  Stop on a map error. Some hardware busy waits have no timeout.
- Existing sector-aligned save sizes take precedence over the detected save
  type. A truncated but aligned file can therefore keep producing short
  backups. Same-named games in separate directories can share a save.
  Preserve external copies before trying a different save type.

## Evidence

The local artwork audit recorded 1,632 unique images for 1,654 of 1,734
games. All 1,632 hashes and headers matched the saved manifest and pack
layout. The other 80 entries have no usable image path. This checks the
local snapshot, not the current contents of a removable card.

The mGBA artwork test mounts a read-only synthetic FAT16 card with generated
game headers. It exercises the actual SD browser and compares all 9,600
displayed pixels before and after the idle redraw. It also tests missing
files, truncated reads, malformed headers and moving to a game without art.
The local pack cases use BFBP, Home, 1.42 and 0000. No ROMs, saves or
third-party thumbnails are bundled. See `preview/README.md` for commands.


The T6.1 run passed 17 artwork cases, 12 NOR directory fixtures (including
a gap at the first physical page), and 29 save checks. The preview drew
16 screens. The packaged binary reached the expected SD-card error after
the splash in mGBA without an Air. Only the test programs provide a virtual
card. The cartridge and the user's microSD were left untouched.
