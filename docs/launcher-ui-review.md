# Launcher UI review

The local candidate uses the pinned stock ARM frontend with the Vesper launcher
and Home grid. The review used two builds of the same source with identical
launcher bytes. The second run included the updated Home footer. The card
was left untouched during review. The private captures and vendor data stay
out of Git.

## What changed

- The selector consumes the pending index before either label is drawn.
  An old fixture forced index 7 and missed the real behavior. Intercepting
  only the initial heading also missed the redraw at 0x8a4cc. The three
  platform calls at 0x89d64, 0x8a4cc and 0x86150 now translate exact FC and
  SFC display arguments. Game titles, folder names and save identities are
  unchanged. The Classic selected row follows the fixed text clip while its
  title scrolls. Both Home artwork builders use one History shortcut label.
- The volume meter formerly covered keys, help text, scroll markers and the
  rightmost thumbnail. On the fixed menus the new rail occupies columns
  627–638 and rows 167–312. Main Settings reserves room for a larger meter.
  Home and the game keep their large meter. The menu and slot input loops
  refresh on volume changes. Settings takes ownership before draining input
  to avoid a stale frame on entry.
- A direct SNES session used to suppress the battery on the stock pause
  canvas. The menu canvas now determines ownership. The New list makes room
  for the page count while Pause uses the right edge. Classic retains its
  original upper-right position.
- Save previously repainted the old list and moved the selection down. Both
  pickers now use the same six rows, dim inactive entries and label the
  selected slot. Save starts on slot 1. Load starts on the first state with a
  plausible header. Navigating to an empty slot no longer advertises Load.
  Both grids check the length and zlib result before painting a thumbnail.
  Save keeps the native file-presence flags even when decoding fails. A
  preview alone cannot establish the integrity of the serialized game.
- Reset and Overwrite use a separate display buffer. They identify the
  action, default to Cancel and require A release. The overwrite branch
  rejoins the existing writer only after explicit confirmation.
- Entering Power directly from a game suppresses intermediate Pause
  submissions. A power prompt opened over an existing screen restores that
  screen on cancellation. A failed save distinguishes state creation from
  file replacement. Choosing plain Power Off warns about unsaved progress.
- Settings measures long locale values before drawing. The music list keeps
  Latin-1 and valid three-byte UTF-8 sequences intact at truncation boundaries.
  Unsupported sequences use a fallback. Numbered rows distinguish tracks
  with missing glyphs or identical shortened names.

## Evidence

The final local run used QEMU, the card font, local artwork and scripted
inputs. It completed 52 New and 34 Classic cases. New platform checks
entered from the tile grid. Classic checks supplied the matching index to
the native selector. The cover pane was empty in the catalog fixture.
The English launcher was exercised with alternate language values, accented
and Japanese test filenames, synthetic favorite flags, empty grids, populated
grids and deliberately damaged preview data in scratch files.

| Check | Observation |
| --- | --- |
| Scrolling | 311 NES and 312 SNES submissions in New. No changed pixels outside the selected row during scrolling. |
| Classic focus | Brightest text against the most common row color rose from 2.75 to 12.35 in the captured pixel data. |
| Battery | Three styles and six readings in each theme. The Classic counter at 1/1, 1/3 and 99/123 stayed on rows 34–51. Pause matched with and without the direct SNES session flag. |
| Volume | The keyboard at mute and full, remapping instructions, both grids, track list, language picker and game list differed only inside the rail. All ten levels produced distinct frames. Controls cleared at timeout and stayed clear through idle poll 129. |
| Save and Load | First focus, movement, held A, empty selection, failed preview, cancellation and explicit overwrite were exercised. Cancelling overwrite restored the picker byte for byte. |
| Power | Direct entry and B submitted only the prompt in the simulated pause sequence. Serialization and rename failures preserved the old scratch state. A successful state and preview round-tripped. |
| Input | The separate ARM scanner fixture passed 32,768 injected button combinations and adjacent-contact, diagonal, USB and mapping checks. Esc alone delivered no core Start or Select bits. |

The local capture harness adds frame recording to the real-font settings and
power fixtures. The tracked regression checks are in
`build/check-stock-shell-{nes-label,reset,pause,home,input,routes}.c` and
`build/check-stock-shell-power.h`. The label fixture now takes just the
candidate executable and follows all three call instructions itself.
The reset fixture takes the executable, pause-frame address and pause-key
address from the matching loader ELF. The pause fixture takes the executable,
game artwork and a disposable scratch directory. Use the pinned stock inputs
and a separate test directory for every run.

## Approved card installation

After approval, the collector preserved progress and logs in private storage.
The installation retained rollback copies of the three changed files. Both
launcher paths and the Home grid matched the reviewed build from `484a6d4`
by SHA-256 on readback. The other 2,218 files retained their preinstall
hashes, including the saves, ROMs, emulator cores, settings and startup files.
Read-only FAT32 checks passed before and after installation. No firmware
update or one-boot test was armed.

## Next device check

Boot the handheld with the updated card. Check the LCD edge at full
volume on Search and on slot 3, wait for the meter to disappear without a
key press, then switch themes and check the Classic battery and count.
Open both lists and watch a long title. Cancel Reset and Overwrite, tap
Power during play and cancel with B. Use a spare slot for Save & Power Off,
then reboot and reload it. Confirm D-pad behavior with physical inputs.
QEMU cannot establish LCD timing, button contact quality or real poweroff.
