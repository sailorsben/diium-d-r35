# FF2 world-map saves

The NES route in the previous launcher (`c7ce06d8…`) ran the stock game
loop and could serialize a complete emulator snapshot. It did not read or
write libretro save RAM. In a fresh process, FF2 showed four empty slots
even after an accepted in-game Save. The ROM's battery flag is set and
the card's FCEUmm core exposes 8 KiB of save RAM.

The local launcher build
`22df17e25d1e52b1e5dcc7cbeeeddda70065cd9816f42d34c6ac65352f9e0413`
handles the exact filename `Final Fantasy II - Chaos Rush 2.2b.nes`.
It stores the four 768-byte records from $6300–$6EFF in
`retro/d35-launcher1/ff2-chaos-rush-2.2b-slots.sav`. The rest of the
8 KiB includes the current party and scratch space. The file contains
only the four slots. Keep it with private progress when archiving.

The launcher loads the bank before the first emulated frame. During play
it compares the slot bytes before and after each core frame. A changed slot
must have the $5A marker, a byte sum of $FF modulo 256, and match the live
party block. This distinguishes the confirmed copy from the temporary swap
at the overwrite prompt. Each confirmed save updates only its own slot.
Loading a snapshot can change the running game's view of RAM, but cannot
publish those changes to the bank. Saving explicitly afterward updates
the chosen slot. The existing temporary-file writer flushes and syncs the
file before renaming. A failed write retries during play and at exit.
An invalid existing bank disables writing for the session and is preserved.

## Reproduce locally

Build the launcher with the existing pinned inputs and
`--vesper-launcher --home-grid`. From the repository root, pass local
copies of the previous and new launchers, card core, ROM and a private
overworld snapshot to the ARM fixture. Use a new private output directory.
The fixture expects slot 1 occupied by a different party record and slots
2–4 empty, with the current party idle on the world map.

```sh
bash build/check-stock-shell-ff2.sh "$OLD" "$NEW" "$CORE" "$ROM" "$STATE" "$OUT"
```

The fixture executes the NES loader, its patched run resolver and the ARM
FCEUmm core under QEMU. It substitutes the device display, audio, storage
paths and controller input. It drives Start, Save, slot choice and overwrite
through the game's own controls. A separate process checks FF2's own title
validation, chooses the slot, and compares the loaded map position and
party. Cases include the old failure, all four slots, an older snapshot,
canceling overwrite, a failed rename, a short bank and an extracted save.
The route and controller fixtures also passed. This does not measure
handheld timing, SD durability or behavior during abrupt power removal.

## Recovery and next handheld check

1. Archive the card's current saves, states and logs before any update.
   Check the current ROM, launcher, core and any existing slot bank.
2. Run `python3 build/recover-ff2-slots.py "$SNAPSHOT"` on archived copies
   to list valid records. Use a known FF2 snapshot outside the overwrite
   menu. Pass a new local output filename to extract its bank. No existing
   output is replaced. A snapshot's live position can be much later than
   its last native save. Compare candidates before choosing any recovery.
3. Preserve any newer bank and both launcher copies. Install only after
   verifying the returned card. The local candidate has not been installed.
4. On the handheld, save in an unused slot on the world map, exit normally,
   power off, boot again and launch FF2 directly. Choose that slot on the
   title screen and verify the same party and position. Retain all original
   snapshots until that check passes.
