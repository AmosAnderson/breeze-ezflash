# T15.6 Save Manager review

[Release v0.15.6](https://github.com/AmosAnderson/breeze-ezflash/releases/tag/v0.15.6)
was built from [aafd64c](https://github.com/AmosAnderson/breeze-ezflash/commit/aafd64c374876d3384bdd0f7a4b3ec0ab74623db).
This review records the T15.6 implementation for future design work.
Save Manager is deferred in T15.7. See [Restore save](../USER_GUIDE.md#restore-save)
and [Mode B](../USER_GUIDE.md#mode-b) for the current controls. See
[upgrading from T15.6](../USER_GUIDE.md#upgrading-from-t156) to preserve snapshots.

The review covered storage and recovery in `source/breeze_save.c`, the
menus in `source/save_manager.c` and the browser, installer and NOR catalog
paths that choose a game's save identity. The [setup reference](https://github.com/AmosAnderson/breeze-ezflash/blob/v0.15.6/EMULATORS.md#save-manager)
describes the six phases.

## Findings resolved

| Risk | Change | Regression evidence |
| --- | --- | --- |
| A failed or stale transfer could replace the wrong bytes. | Recheck the preview, pending marker, selected game and destination. Publish and read back a separate Safety copy before writing. | Pending marker, wrong physical slot, stale preview, injected rename error and both cartridge directions. |
| A missing live file with a surviving Previous file could block recovery. | Compare against Previous and allow republishing it even when checksums match. | Synthetic FAT16 recovery with the live path absent. |
| A damaged length could make replacement impossible or lose the displaced file. | Permit exact-length preservation up to 128 KiB while restricting restore sources to compatible sizes. | A three-byte damaged file retained its original size and checksum. |
| Failure during a slot overwrite could lose the label. | Keep both snapshots in Safety during publication and try to reinstate the old slot on failure. | Failed the final rename and verified the original slot contents. |
| Different emulators can have the same file size. | Filter incompatible known platform suffixes and require source confirmation. | Tagged mismatches rejected, compatible and untagged legacy names handled. |
| A same-named SD game could reuse an unrelated history. | Offer a separate installation name and prompt before reusing existing live or automatic history. | Alternate name preview, cancelled installation and original match verified in the production browser. |

## Verification and remaining limits

- The ARM save fixture passed 355 checks. The browser fixture also exercised
  a read-only recovery scan, report creation and bulk export with no installed
  games. Tests used synthetic storage and cartridge data.
- NOR, browser, theme, cheat and native add-on regressions passed. The
  emulator loader checks used synthetic core fixtures and did not run games.
- B1, S8 and full hardware builds passed memory checks. Each left 5,192
  bytes of EWRAM spare. The smallest hardware IWRAM stack allocation was
  9,252 bytes. Peak runtime stack use remains unmeasured.
- Package checks passed for all three profiles, including the SHA-256
  digest, feature strings, guide and emulator checker.
- No physical FW5 cartridge was tested. The
  [T15.6 hardware checklist](https://github.com/AmosAnderson/breeze-ezflash/blob/v0.15.6/preview/README.md#save-regression-coverage)
  still requires validation of real bank selection, renamed installs, persistence and Mode B
  reassignment. CRC32 and file timestamps cannot establish save ownership.
- Recovery assumes a readable filesystem. Failed writes can leave partial
  files and Safety copies on the same card. Keep an independent backup.
