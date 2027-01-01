# Device findings

**FF2 cartridge saves, local build.** A world-map Save reached FCEUmm's
battery RAM, but the previous NES route had no persistence for that RAM.
All four slots pass cold Continue on the patched ARM route. An archived
slot also resumed on the world map. The card was unavailable for checking
current progress or installing the fix. See [FF2 saves](ff2-cartridge-saves.md).

**Launcher UI installed, pending physical review.** The two native list-heading
calls and the secondary platform label draw after the selector has consumed
the requested system. Both themes now say NES and SNES on the tested
catalogs. The selected Classic row and the volume and battery overlays
were checked on the actual 640 × 480 output buffers. The direct-game power
path no longer submits a pause frame around the prompt. See
[launcher UI review](launcher-ui-review.md) for evidence, limitations and
the next handheld checks. Both launcher paths and the Home grid matched the
approved build on card readback. The other 2,218 files retained their hashes.

**Physical power button, 2026-11-21.** Home previously polled the power status
register only while displaying the New grid. The startup config hook now maps
the same read-only register once. The input scanner latches its rising edge.
The shared menu reader consumes taps on interactive screens. During play the
stock pause predicate consumes the tap without changing the player's input.
Both the standard and IGS pause routes use their native cleanup and slot picker.
The launcher requests shutdown on the first menu poll after the core exits.

The pinned stock state writer can return success after a failed allocation or
file open. Save & Power Off checks the active core's serialization result,
compresses its state, then flushes, syncs, closes and renames the temporary
file. Standard slots include the stock-format thumbnail in the same write.
IGS appends its own preview. Existing slot paths and direct-SNES core suffixes
are preserved. Cancelling the picker or a failed save keeps the game loaded.

ARM checks in both themes covered the power contact, button release, cancel,
save, plain shutdown, failed serialization and failed file replacement.
The slot fixture exercised first focus and the occupied-slot prompt. In a
separate replay with the card's NES core and FF2, the stock loader restored
all 2,048 bytes of work RAM from a shutdown state after 80 more frames of play.
Physical acceptance requires a tap from a list and a running game, a reboot
after Save & Power Off and loading that slot on the handheld.

**Classic battery, New volume and D-pad return (2026-11-21).** The stock UI
submit hook filled a 90 × 33 rectangle with a flat color behind the battery.
The new hook saves the header pixels, submits the selected battery style on
the artwork, waits for the display worker, then restores the source. ARM
frame captures on the original carousel artwork match every source pixel
outside the badge. Running the unmodified firmware's DisplayADC on a 640 ×
480 frame with its embedded battery sprite places it in columns 570–617 and
rows 2–25. Classic aligns the selected battery style to the same right edge.
The solid case fits within that footprint. On the same canvas the vendor
page counter with the stock font draws 1/3 and 99/123 on rows 34–51.
The Settings theme preview follows the selected theme immediately.

The hardware key thread owns the volume level and on-screen timeout. New
uses that state for its right-side meter on the grid, stock lists and game
frames. Volume in Settings reserves a separate column. While compositing
gameplay, the launcher uses a temporary chunk-backed frame and handles
padded rows. The idle Home test checks that the timeout restores the entire
image. Classic brightness, language, hardware volume and New Settings share
one serialized XML update. The ARM tests switch themes in both directions
and exercise the vendor's actual settings loader after changing levels.

The returned card had the previous FF2 trace. Its nine overlapping pairs
are described below. A standalone cardinal press is immediate. When a
second axis joins a held cardinal, the physical pad keeps the first for
60 ms in gameplay. A clean turn is immediate and a sustained diagonal
passes through. Launcher navigation keeps its first axis throughout the
overlap. USB directions bypass this treatment. Replaying Down with two
frames of Left starting on held frame 16 in the first FF2 save changed the
old launcher's field coordinates. On the candidate they matched Down alone
through all 101 movement frames.

For the next physical check, use the D-pad to walk and to navigate menus,
then return to Home or use the normal Power Off dialog. The launcher saves
the first 32 completed adjacent contacts to
`retro/d35-launcher1/dpad-overlaps.log`. Rows record onset, duration, initial
direction, combined directions, release and which input reader sampled the
overlap. A later boot preserves the file. The raw contacts cannot identify
thumb position or establish switch damage. Physical handling and the display
on this revision still need a handheld run.

**FF2 opens its party menu after Save State (2026-11-18).** The returned
card has two FF2 states. The second state's thumbnail shows the world map,
but its FCEUmm controller latch contains `0c` (Select and Start). Replaying
that state with no buttons opens the party menu. The first state's latch is
zero and its field scene stays open. Neither state identifies which physical
contacts caused the input.

The vendor's GPIO scan at `0x15a74` merges the dedicated Esc pin (0x206)
into native mask 9. Start (0x30c) and Select (0x30f) also make that mask
together. The frontend checks for 9 before the frame runs. Its input thread
can publish a new sample between that check and the subsequent
`TurboKeyProcess` call at `0xa4554`. The resumed path also reaches the frame
without a second menu check. In the reproduced timing window, Esc alone
produces the same FF2 party-menu pixels as a physical Start press.

The launcher now retains the separately sampled physical and USB Start
and Select bits when it prepares player one's game input. The menu still
sees its usual chord. The stock ARM scan and libretro callback passed all
32,768 combinations of the 15 built-in controls, along with USB, rotation
and remap cases. On the actual card core under QEMU, from the first returned
state, corrected Esc is pixel-identical to idle. A separate Start press
opens the party menu on both builds. The second state already contains the
press when restored. The opening battle still matches all 256 × 224 pixels.

**Physical control capture.** Start the Chaos Rush FF2 entry, tap the
directions and any suspect buttons individually, then use Esc → Save State
and confirm a spare slot. Exit to the launcher normally. The first session
that saves and exits writes `retro/d35-launcher1/ff2-controls.log` with the
boot ID. Later launches leave the capture available for collection. The
handheld's contact transitions and the launcher/game observations each keep
their last 256 changes. Both sections use kernel monotonic milliseconds and
report dropped history. An edge shorter than the vendor's hardware scan can
go unobserved.

`gpio` uses the native masks in the [board input table](boot-and-hardware-contracts.md#gpio-abi-and-complete-direction-translation),
with Esc alone represented as `10000`. `usb_pair` records USB player one's
Start and Select bits. `native` is the stock menu word. During gameplay,
`before` and `after` are the native word on either side of the filter,
and `retro` is the logical button mask after remapping. This test can show
stuck or repeated digital inputs at the handheld's scan rate.

**Returned D-pad and save trace (2026-11-18).** The handheld booted both
the FF2 input fix and the 256 × 224 viewport. The raw trace retains the
last 256 of 783 contact transitions, covering about 162 seconds. Its
225 gameplay records agree with the board-to-libretro mapping. Both Esc
presses delivered zero to the game. The slot write succeeded and gameplay
resumed at neutral. The following input was Down 1.67 seconds later.

The D-pad reported five Down + Right holds (20–1,680 ms) and four Down +
Left holds (40–120 ms). All nine reached FF2. At 239.610 seconds the pad
reported Down. Left joined 20 ms later and released after 40 ms while Down
stayed pressed for a further 1.24 seconds. The longest overlap began and
ended on Right. No opposing directions appeared in the retained trace.

Using the returned ROM and both saves, an ARM replay drove independent
GPIO pins through the launcher and the card's NES core. For each of the
101 held frames, Down + Left followed Left's map coordinates and Down +
Right followed Right's. In the first save, Right and Down + Right both
traveled six tiles right, while Down traveled six tiles down. In the
second, a blocked horizontal direction also blocked the combined input.
In a separate desktop FCEUmm replay of the first save, adding Left for two
frames during a Down hold produced a one-tile sidestep when the overlap
began on held frame 16 or 17. Starting it in the first few frames produced
the same path as Down alone. The game's position within a step matters.
The physical trace has no thumb position or game coordinates, so it cannot
identify a faulty switch or assign a particular on-screen step to one event.
For a targeted follow-up, press and release Down several times with a pause
between presses, then repeat with Left and Right. Save in a spare slot and
exit normally while the recorder is armed.

**Exit dialog.** The pause menu uses the Power Off artwork generator and
focus outline for Cancel, Save & Exit and Exit. Cancel has initial focus.
ARM captures of all three choices in New and Classic have centered text
(at most half a pixel of horizontal offset) and match the Power Off
background dimming. The menu remains usable if the artwork is missing.

The approved panel is installed on I:. The installer verified all 2,221
card files and a clean FAT32 volume. An ARM replay using the launcher,
artwork and theme read back from the card matched all three reviewed
panels pixel for pixel. Display on the handheld still awaits a boot.
The returned trace is preserved as `ff2-controls.previous.log`; the next
FF2 session that saves a state and exits normally can write a fresh trace.

**Initial Save State selection.** Both launcher copies on I: match build
`442c893f…`. An ARM replay using the installed executable, the card artwork
and copies of the two FF2 states shows the slot 1 border on the first frame.
All 640 × 480 pixels match the previous launcher's frame after pressing Right.
The native picker passed empty and occupied slot tests, held A at entry and
at overwrite confirmation, navigation, and B to cancel. The installer verified
2,221 card files and a clean FAT32 volume. Handheld confirmation is pending.

**FF2 cutscene edges (2026-11-18).** A returned handheld boot has matching
boot, NES and orderly shutdown receipts with `overscan=disabled` and
`submitted=256x240 pitch=512`. The earlier horizontal-crop fix was live.
In a separate replay of the opening scripted movement, the unmasked bottom
eight rows briefly repeat the throne-room carpet while the rows above are
black. The clean Japanese ROM shows the same wrap. The installed Chaos Rush
ROM and the Japanese ROM also have byte-identical dialogue dimensions and
sprite-priority routines. In the reproduced Minwu and Hilda dialogue, the
bottom border of the opening box can cover the tops of the sprites. Sprite
colors did not appear inside the fully opened box in the tested frames.

The Chaos Rush list entry now submits 256×224 from the 256×240 core image,
trimming eight rows at each vertical edge. Every pixel of the 219 sampled
cutscene frames and the opening battle matches the central rows of the
previous build through the ARM launcher. The battle's left border remains,
and the other NES path still submits 256×240. The test checks alternating
chunk ownership, source completion before release, and the stock driver's
scaler request. The user-visible result and physical timing need a cold boot.
Both launcher copies on I: now match build `7a9bd7b7…` from `1e78ca5`.
Readback verified all 2,217 card files and clean FAT32. The pre-install
sparse archive `ff2-vertical-edges-before-20261119T041444610345Z`
records the previous build and preserves the returned progress and logs.

**FF2 left-edge follow-up (2026-11-18).** Ben still sees the cutoff on the
handheld. The archived installed launcher (`83c42294…`), the card's
FCEUmm core (`d8a9a87a…`), and its display driver (`2c0134b3…`) were
exercised together under ARM/QEMU with the margin-patched ROM from the
installation receipt. The vendor NES loader passes the patched environment
callback to the real core. At replay frame 3,722, FF2's enemy and action box
borders are intact. The driver queues 256×240 RGB565 at pitch 512 and
requests a 256×240 source at (0,0) for the 640×480 LCD. The stock-launcher
control requests 240×224. Its entire frame is the exact central crop of the
full frame, including the missing left edge.

Both launcher copies, the NES core, driver and ROM on I: match the tested
hashes. The live card's boot and shutdown records are byte-identical to
the November 18 archive. That archive retains the same boot ID as the
November 17 archive taken before the launcher install. A fresh cold boot
with this card is needed to tie the reported clipping to these binaries.
If that boot used the patched binary and matching driver,
verify the actual scaler/scanout and reproduce the exact clipped scene
before changing the renderer. The ARM fixture supplies chunk memory and
intercepts the scaler calls. It does not measure the panel.
[ARM fixture](../build/check-stock-shell-nes-viewport.c).

Launcher build `014e04d6…` adds an on-device receipt at
`retro/d35-launcher1/nes-viewport.log`. After quitting a NES game, it
atomically writes the boot ID, the overscan response, and the first game
frame dimensions and pitch passed to the display driver. For FF2 the
expected record is `overscan=disabled` and `submitted=256x240 pitch=512`.
The check runs as part of the stock NES loader lifecycle and writes after
gameplay. In ARM/QEMU the receipt passes and the FF2 battle frame matches
the previous full-frame build byte for byte. The stock crop control still
reproduces the missing border.

Installed on I: in both launcher locations from `b8dca45`. The installer
verified all 2,216 card files and clean FAT32, and independent readback
matched both launcher hashes and the FF2 ROM hash. The sparse archive
`nes-viewport-before-20261119T034100687730Z` retained the previous launcher
and added zero new progress or log bytes to the archive store. A cold
boot, FF2 action-box check and normal game exit are pending.

**FF2 NES edge crop and launcher fixes (2026-11-17).** The user's Chaos Rush
2.2b ROM shows the same battle-window cutoff in a browser emulator and on the
D-R35. A copied D-R35 FCEUmm core reports 240×224 with its default overscan
crop and 256×240 with `fceumm_overscan=disabled`, using identical ROM bytes.
The compiled launcher now supplies that option and passes an ARM callback
check. Its NES label, ROM-counter/battery separation and confirmed reset pass
focused stock-derived ARM checks. These are offline findings; a physical boot
and FF2 battle screenshot still need checking. Installer archive
`nes-ui-before-20261117T150138017649Z` captured the pre-install state.
Both `retro/vrtemu` and `retro/d35-launcher1/vrtemu` changed from SHA-256
`4575af08eda0243f35573c833c8faa3b4b9e7c8783738b4b11bf9344819718ab`
to `83c4229403df0e11ba4dd7fa8f2b824b3af38b7d50faef9d69dc0f43f39928ae`.
The receipt verified all 2,216 card files, unchanged cores and ROMs, and a
clean FAT32 volume. Translation and full-name work is tracked in the separate
private [FF2 Famicom English](https://github.com/sailorsben/ff2-famicom-english)
repository; it is not a playable release yet.
The clean Japanese FF2 ROM in `E:\R35\003\Final Fantasy II (Japan).zip`
matches the translation author's published CRC32 `B7327510`, MD5
`74669F264DF775499830F9E6FB60A1E7`, and SHA-1
`1A9E01A29472F1161BD16E1B4D76994346A505F6`. The current English ROM
retains the original battle window position bytes at ROM offsets `0x31153`
and `0x31193`. Some menu windows were widened to 32 tiles, making the core's
8-pixel overscan crop particularly visible. An exact clean-versus-English
audit in the FF2 repo found 23 selected gameplay regions byte-identical,
including encounter tables, equipment and monster properties, battle core,
and the original movement path. Remaining translated code requires review.
The official Chaos Rush 2.2b download contains separate translation and
B-button dash IPS files. Applying only the translation IPS to the verified
Japanese ROM reproduced the user's current English ROM byte for byte (SHA-256
`46c85354b62df28726e338c3cbd1286474db646cc5bf453f15485303db633fc8`).
The FF2 repository now contains a source-only, hash-pinned baseline builder;
the requested complete-name ROM still needs text-layout work.

**Permanent direct SNES launcher (2026-11-13).** The returned boot log
confirms the new internal firmware started the direct launcher. The
consumed update was removed after archival. The five original FF6 slots
match their pre-flash hashes. Copies for the direct core loaded through
the ARM launcher fixture and are on I: for handheld resume.
[Firmware and boot procedure](direct-launcher-firmware.md).

**Interactive Star Fox audio return (2026-11-12).** The launcher reaches
44.1 kHz native PCM with the full 6,615-frame prime. Both sessions underrun
on tick 195. The preceding 54 intervals produce about 38.25k frames/s
against the 44.1 kHz sink. Both runs report zero display-credit skips.
[Handheld return](starfox-launcher-audio-test.md#handheld-return).

**Theme test handheld return (2026-11-12).** Both markers were consumed and
the launcher saved New with Frame Skip Off. The boot log cannot establish
both visual transitions. Star Fox used the qualified core through the
stock audio writer. The reported clicks have no live PCM trace.
[Handheld return](stock-shell-prototype.md#theme-test-handheld-return).

**Adaptive BRR handheld return (2026-11-11).** All ten pairs complete with
exact output and zero sustained cache ticks. The disabled new core misses
the 1% mean CPU tolerance in Mario and Ranger. Both markers are consumed.
[Handheld return](snes-brr-device-test.md#handheld-return).

**Launcher search and Settings test (2026-11-10).** The exact ARM worker
passes the card's updated index through search and paging. Both Settings
labels pass the artwork fixture. I: is armed for one boot with the tested
Star Fox revision in both game indexes.
[Launcher test](stock-shell-prototype.md#search-and-settings-test).

**Interactive stock-shell launcher preparation (2026-11-10).** Offline
checks cover five games, the Star Fox border transition, stock emulator
routes, settings and menu audio. The launcher is staged on I: with the
test markers unset. Live menu and game audio remain to be checked.
[Preparation](stock-shell-prototype.md#playable-launcher-preparation).

**Corrected Star Fox full-screen return (2026-11-10).** The handheld
completes all 1,200 Corneria ticks in 19.975 seconds with zero PCM
underruns. The longest 256×224 scaler call is 2.529 ms. The visual result
still needs direct review. [Handheld return](starfox-fullscreen.md#corrected-handheld-return).

**Star Fox full-screen return (2026-11-10).** The first 226×190 viewport
produced a 3.267-second scaler call, filled the display queue and caused an
audio underrun. Warmup and worker cleanup completed. The replacement feeds
the scaler the original 256×224 input size. [Handheld return](starfox-fullscreen.md).

**Star Fox LCD and PCM return (2026-11-10).** Both silent windows complete
1,200 ticks. Identical-picture reuse avoids 801 scaler jobs and reduces
elapsed time from 20.835 to 19.813 seconds. Native PCM stops at 22 versus
40 ticks. Both runs show 384 frames of application-pointer drift and
`SYNC_OBSERVE errno=77` in `SETUP`. Both markers were consumed and FAT32
is clean. [Handheld return](stock-shell-display-test.md#handheld-return).

**Stock-shell prototype (2026-11-10).** The local stock-derived ELF opens the
PGO SNES core directly. The stock menu/locale packs and other system dispatch
remain. All five offline replays preserve visible output and PCM with frame
drop off. Star Fox avoids 802 identical submissions. New stereo PCM menu
music and the optional frame-drop control are offline only. I: is unchanged.
[Prototype and measurement gate](stock-shell-prototype.md).

**Current game loader (2026-11-10).** The card's normal SNES route is
`main` → `vrtemu` → v11 `emu_sfc.so` → `emu_sfc_plus.so`.
The extracted ARM loader verifies the extension mapping, callback order
and ROM handoff. The installed adapter accepts the profile-guided core
through `D35_PLUS_CORE` in the ARM fixture.
[Current loader audit](stock-snes-loader.md).

**Throughput follow-up (2026-11-10).** Profile-guided compilation saves
6.6–7.9% in the paired Star Fox ARM/QEMU replay and 3.6–11.7% in the
other four games, with exact output. The renderer can return a compact
target without writing any visible pixels. Retaining the full layout and
checking byte equality makes 801 of 1,200 Star Fox scaler jobs redundant.
The native reserve model shows why a viable mean can still empty the PCM
ring. Physical savings and complete reserve recovery are pending.
[Measurements and prototypes](snes-native-throughput-followup.md).

**Native combined-core return (2026-11-10).** Star Fox completes the full
cold replay and 13 LCD flips. Native PCM returns errno 77 in SETUP during
call 14, with the same 384-frame application-pointer drift as the older
failure. The runner exits cleanly. Sustained native
playback and reserve recovery remain unverified. The returned FAT32
volume is clean and both markers are consumed.
[Physical return](snes-superfx-native-test.md#physical-return).

**Physical Super FX test (2026-11-10).** The combined build saves
3.91% mean Star Fox core CPU against full-tile on the A7. The
same-binary toggle saves 7.34%. All replay checks pass. That return
had a dirty flag, which a subsequent FAT32 mark-clean scan cleared.
[Physical results](snes-superfx-device-test.md).

**Physical raster test (2026-11-10).** Full-tile Mode 2 strips save
30.1% mean and 21.9% p95 Star Fox core CPU on the A7, ahead of clipped
strips. All 12 pairs match replay pixels and PCM. Full-tile strips
average 15.793 ms against 16.688 ms, with 398 calls over budget. Native
playback and audio reserve remain unmeasured for this candidate.
[Physical results](snes-raster-device-test.md).

**Shared core scheduling follow-up (2026-11-10).** Each NTSC replay calls the
APU at 262 scanline ends per frame. Combining even two of those service
intervals changes F-Zero and Star Fox PCM in offline replay. Separate clock
and unity-rate PCM staging changes preserve the frozen output. Their
individual A7 cost and reserve impact still need the physical comparison.
[Core boundaries and results](snes-core-boundaries.md).

**Current throughput investigation (2026-11-10):** the exact installed kernel
has a vendor low-reserve fill path that copies the previous PCM period and
advances `appl_ptr` three times before a fourth-fill DROP. This accounts for
the last physical Star Fox signature. The first three valid physical calls
average 27.48–27.66 ms of core CPU. New savings in the
[architecture scorecard](snes-throughput-architecture.md) are offline QEMU
comparisons only, including the qualified hidden-replay raster change.

Replay-aware physical return: all 20 windows attempted; 16 clean bounded windows across Mario, Metroid, F-Zero and Ranger, all below the 20% headroom target. All four Star Fox replays complete, then native PCM fails after four gameplay calls with errno77/SETUP. No stall or forced shutdown. UART85-86 IRQ/sec; saves/evidence preserved, clean FAT, no card writes/full backup. See [return analysis](fivegame-replay-return.md).


Matched five-game replay-aware test qualified: all 20 ARM oracle windows
(24,000 measured pixel/PCM/sample-count calls plus 34,624 cold calls) pass with
unchanged core/plan/ROMs/states/inputs/oracles. Star Fox now has visible progress,
bounded durable call/abort records and a 60-second no-progress supervisor guard.
Display metrics reset before native audio/measurement. Native provider, replay/
watchdog, kernel-wrapper and installer fixtures pass. Fresh sparse archive hashes
1,643 files, stores zero content bytes, FAT clean. Armed on I: from pushed
`9650e18`; independent full 1,674-file set, 1,642 protected hashes, 29 payloads,
two markers, normal init and FAT pass. Verified kernel UART, all saves/evidence
and both Vesper screens preserved; no firmware update or full backup.
Measurement-only; physical results, A7 saving and remaining deficit pending.
[Current matched test and procedure](fivegame-replay-test.md).

Fresh powered UART verification passes after reflash: both complete 8-MiB
reads match the corrected firmware and decompressed kernel, preserving both
Vesper screens/rootfs. Fresh boot ID; no runtime UART module/patch endpoint.
IRQ19 is 85.33–86.35/s before and 85.37–86.38/s after readback, passing the idle
flood gate. User confirms stock return while plugged in. All saves and prior
evidence unchanged; clean FAT. Sparse return inventories 1,643 files and adds
only 8,611 content bytes. Exact normal init restored; all 1,642 other files and
returned evidence verify unchanged, final FAT clean. Independent final file-set/
init/stock/ADC/settings/unarmed checks pass. No update/test armed, full backup or
firmware writes.
[Verified return and restoration](uart-kernel-reflash-return.md).

UART reflash boot accepted by user: both Vesper screens and stock launcher.
Fresh strict sparse return hashes 1,601 files, adds zero content bytes and passes
FAT. Saves/states/stock/prior evidence are unchanged; returned stock settings and
swapfile changes are preserved. No fresh flash/IRQ measurement exists on this
return. Exact used firmware trigger removed; unchanged qualified read-only
two-pass SPI/UART verification armed from pushed `d72b89b`. Independent complete
file-set/1,599 protected hashes/payload/marker/FAT checks pass. No firmware writes,
UART module loads, emulator test or full backup. Exact kernel bytes and idle IRQ
acceptance for this reflash remain pending one physical verification boot.
[Current return and verification procedure](uart-kernel-reflash-return.md).

Battery follow-up: user reports charging to the green indicator restored normal
battery behavior, then authorizes the UART firmware reflash. Actual depletion is
now the supported explanation; the stock ADC false-low mechanism was never
observed on this device. Reuse the exact previously physically verified kernel
UART image, preserving both Vesper screens/rootfs and battery configuration.
All original qualification/artifact hashes verify; fresh ARM driver/updater
checks and 11 unarmed-card staging fixtures pass. Sparse return adds zero content
bytes. Normal init is restored and exact Code.bkp is armed from pushed `ec128b3`.
Independent final file-set/1,599 protected hashes/full ZIP/CRC/init/FAT checks pass.
Both screens, saves/evidence and host rollback preserved; no full backup/game test.
Physical reflash pending.
[Current reflash and procedure](uart-kernel-reflash.md).

Stock battery trace: the exact SD frontend ignores ADC errors and masks the
ADC driver's timeout flag. Each sample opens a fresh client with saved value zero;
a semaphore timeout returns 0x8000, which becomes critical zero after masking.
Both GPIO checks can override this; a critical state blocks further heartbeat
sampling and can display the warning then request poweroff after five seconds.
49,152 exact ARM sampler cases and intercepted menu shutdown pass. Configuration
and SD frontend match the pre-kernel-flash archive. User reports rollback did not
clear the symptom; the actual runtime ADC/flags/GPIO cause remains unmeasured.
Sparse return retained; only the used rollback trigger was removed after full
preservation/FAT gates. All 1,600 remaining files, including every save and state,
verify unchanged. No update/test armed, flash or full backup.
[Trace, evidence and remaining diagnostic](stock-battery-trace.md).

Obsolete card test cleanup complete: 9,405 files removed after host byte/hash
verification; 1.57 GiB of FAT space reclaimed, 1,601 files remain. Preserve all
683 save/state files and unique evidence, including 2,046 recovered text records.
One unmatched executable retained. Collector gap fixed/tests pass. Independent
remaining hashes/save paths/rollback ZIP/UART hooks/unarmed-game/FAT checks pass.
The rollback was left armed at cleanup; the newer battery trace supersedes that state.
No full backup. [Plan and preservation](card-test-cleanup.md).

Battery regression investigation: exact pre-kernel Wings2 rollback qualified,
with both Vesper screens/rootfs preserved and proven card UART hook restored.
Eleven firmware groups and seven staging cases pass. Armed from pushed `481415f`;
independent readback verifies 11,003 protected files, exact file set, full rollback
package/original kernel/UART payloads and clean FAT. No game test or full backup.
At staging, physical rollback and battery outcome were unproven. The user now reports rollback with the same warning; see the newer battery trace.
[Current rollback and procedure](battery-rollback.md).

Five-game powered return: Mario, Metroid and F-Zero complete first blocking
windows; Star Fox cold replay is aborted after 102.97s while F-Zero remains
onscreen. Replay call count is missing: slow progress vs stall unresolved.
Ranger/candidate arms not started; zero matched pairs. UART idle IRQ windows
remain 85-86/s. Battery warning after extended plugged-in time is a reported
unresolved regression, not cleared by IRQ/readback success. Saves/evidence exact,
FAT clean, 6,049,004 sparse bytes; zero card writes, no full backup or rearm.
[Current return and battery boundary](fivegame-kernel-return.md).

Powered verification passes on a fresh boot: both 8-MiB flash passes match the
exact corrected kernel image, with both Vesper screen payloads/rootfs preserved.
No runtime UART patch module or endpoint exists. IRQ19 is 85.36-86.36/s and
85.37-86.37/s, passing the declared idle flood threshold. User confirms stock
remained on while plugged in. Prior shutdown cause remains unproven; low battery
is plausible. Saves and all prior evidence unchanged; FAT clean. Sparse return
hashes 10,906 files and adds only 8,219 evidence bytes. No full backup.
Original normal init restored exactly; all 10,905 other files verify unchanged.
Independent init/file-set/unarmed/FAT checks pass. No tests or firmware update armed.
[Boot return and read-only verification](uart-kernel-return.md).

Five-game physical return: Mario, Metroid and F-Zero each complete their first
1,200-call blocking window. Select+Start aborts Star Fox's silent cold replay
while F-Zero remains onscreen; no process crash or forced timeout is recorded.
Ranger and all candidate windows remain untested; zero matched policy pairs.
Safe cleanup/stock return, UART, saves and prior evidence verify. FAT clean,
6,065,591 new sparse evidence bytes, zero card writes, no full backup or rearm.
[Physical return and limits](fivegame-physical-return.md).

Ranger black screen and Star Fox state divergence are fixed in an isolated
candidate; a newly exposed SuperFX direct-target pixel failure uses the
full-layout compatibility path. All five reach inspected gameplay and pass
14,656 strict compared calls, all18 FFVI regression scenes and ten frontend
mock boot/audio cells. UART/saves/evidence preserved; no card access or full
backup. The rebuilt core still needs physical A7 qualification.
[Fixes, gameplay and evidence](five-gameplay-fixes.md).

Matched FFVI physical return:78/80 clean bounded windows. Both48 ms blocking
controls fail; both candidates complete1200 renders/all seven bursts with12
and9 presentation skips. All ordinary and24 ms cells pass. Lowest candidate
sampled audio reserve:237 frames (5.374 ms). Ben observed no obvious issues.
UART/init, saves and prior evidence preserved; FAT clean. Sparse collection
only, zero card writes, no new full backup. I: remains unarmed.
[Physical return and limits](presentation-ffvi-return.md).

**Matched FFVI package qualified, 2026-10-16:**80 actual-runner ABBA/reversed
epochs use one unchanged core and policy-only pairs across18 original contexts,
plus24/48 ms matched bursts.96,000 real-core rehearsal calls/all56 burns,
native credit/fault/drain, firmware/reap and installer rollback checks pass.
All10,093 existing card files archived; FAT clean, no preparation card writes.
Actual A7 costs, reserve recovery, panel/input/audio and production promotion
remain unqualified. [Test and acceptance boundaries](presentation-ffvi-test.md).

**Latest offline integration, 2026-10-15:** pressure3's presentation policy now
runs in an isolated actual-emulator candidate.21,600 exact pixel/PCM/state calls
across18 FFVI contexts,192 actual board states, worker ownership/join and real
runner/native PCM/resume/control checks pass. Forced busy credit retains120
renders/all PCM with80 presentations/40 skips; blocking control120/120.
Production PCM/fault capture stays unchanged. No new A7 saving or handheld
cadence/input/audio acceptance; physical package/test outstanding. No card
access/install/rearm; last verified card state is the unarmed return below.
[Integration and evidence boundaries](presentation-runtime.md).

**Latest physical result, 2026-10-15:** pressure3 survives six48 ms bursts,
180 valid produced quanta/175 presented/five intentional skips, versus blocking
control59 completed then failure at second burst. First five recover prime lead
in19.5–20.0 ms after observed minima; last ends production/drains.24 ms passes
both/no skips;80 ms fails both. All77 cells complete,62 accepted. Post-first48 ms
reservation wait0.004 versus11.480 ms. Sustained12/16 ms added-load failures
remain. New policy has bounded synthetic proof, pending full-core/visual tests.
Strict9,457-file/FAT/hash collection; I: unarmed, UART retained72.37/sec, no
card writes/rearm. [Full comparison](render-pressure3-return.md).

**Current I: installation, 2026-10-15:** pressure3 armed once from pushed
`678643a`. Atomic try-reservation skips only presentation when display credit
is busy; all rendering/load/audio work retained.77 phases include seven matched
blocking controls.192 actual board ownership states plus controller/audio busy
fixtures, oracle/mock/firmware guards pass. Fresh archive/FAT/protected-file/
payload/marker readback verifies; UART/prior tests preserved. Physical recovery
and skipped-presentation effects pending. [Details](render-pressure3.md).

**Latest measured budget, 2026-10-15:** pressure2 completes70 phases,58 accepted.
Light render+8 ms added CPU/frame passes180 quanta at12.036 ms main CPU;
+12 ms fails at57 completed. Six24 ms bursts pass; first five recover prime
lead within5.33–10.94 ms after observed minima.48 ms does not recover before
next burst/pointer fault;80 ms fails on first event. After first48 ms burst,
valid frames30–58 wait11.452 ms for display credit despite4.385 ms main CPU.
Audio-aware presentation/recovery is a measured lead; sustained heavy row/core
work remains over budget. No exact ceiling or long-duration threshold claim.
Double-drain fixed physically. Archive/FAT/hash gates pass; UART72.29/sec,
I: unarmed, zero collection writes. [Full results](render-pressure2-return.md).

**Current I: installation, 2026-10-15:** corrected pressure2 is armed once from
pushed `fa3005d`. Single drain owner, light static steady/burst load sweeps and
executed-load counts; focused actual-controller/threaded-owner negative/failure
fixtures plus all70 mock/oracle/wrapper checks pass. Fresh strict archive,
three clean FAT gates and protected-file/payload/marker readback verify. Prior
pressure1 evidence and permanent UART correction preserved. Physical results
pending. [Correction, validation and run instructions](render-pressure2.md).

**Latest pressure-test return, 2026-10-15:** all 70 phases finish; 50 non-audio
passes, five complete valid audio-production runs followed by the new
controller's extra-finish error, 15 heavy production failures. Prebuilt display
is about 60 fps at all three sizes; dense NEON rows cost 20.317 ms main CPU.
Queuing helps, cached colors do not; bursts never reach their first trigger.
No hardware ceiling proved. IRQ19 stays 72.39/sec, no UART faults/bypass. Strict
archive/FAT/protected hashes verify; I: unarmed, no card writes or rearm.
[Full physical analysis](render-pressure-return.md). Older status entries below
describe earlier steps.

**Current I: installation, 2026-10-15:** ROM-free 70-phase `render-pressure1`
installed and armed once from pushed `26e9d3d`, after a fresh strict archive.
FAT, protected files, payloads and both exact markers verify; UART correction
remains enabled. Physical acceptance/timing pending.
[Installation](render-pressure-installation.md).

**Independent pressure test / matching driver review,2026-10-15:** ROM-free
70-phase lab is built and qualified offline. It separates
actual project row kernels, memory copies/mappings, queued/serial display, audio,
load bursts and added measurement cost.60 oracle cases,70 short mock cells and
recovery/guard checks pass; physical capacity remains unmeasured. Recovered
kernel ioctl0x80045004 takes a scalar millisecond timeout clamped5000; helper
converts with __msecs_to_jiffies and uses a completion waitqueue. Vendor3000
is a maximum timeout, not a fixed delay. No new MMIO/ioctl mode. Reconstructed
module-build config is not physical boot-config proof.
[Details](render-pressure-lab.md).

**Latest physical return,2026-10-15:** persistent UART correction stays attached
through all48 FFVI epochs, fault/bypass0. IRQ19 is71.63/sec versus prior6,920.94,
98.965% lower over16.4minutes. Valid windows rise44→46: raw Meteor0/2→2/2;
APU-only Meteor still0/2. Candidate40/40 remains clean, reserve improves36/equal4.
Quasar pricing gains129 reserve frames but retains its draw-order CPU regression.
No general CPU speedup or20% margin is proved. Strict8,275-file archive, clean
FAT, exact payloads/stock/ROM/progress; only prior swapfile changes. I: unarmed,
UART fix retained; no card writes/rearm. [Full result](snes-uart-retest-return.md).

**Current I: installation,2026-10-15:** persistent UART fix1 plus the unchanged
48-epoch FFVI suite armed once in a separate directory, from pushed46ddf9a.
Strict7,829-file archive; four clean FAT gates;7,827 protected prior files and
stock/ROM/progress verify. Only normal-init and owned test dispatcher change;
the original init and all previous test evidence remain preserved. Correction
loads before both test and stock; future boots retain it. Physical persistent
boot, sustained gameplay and improvement remain pending. [Procedure](snes-uart-retest.md).

**Persistent UART correction / next measurement,2026-10-15:** TX1 causal idle
suppression passes98.994%; fixed service is now built without a diagnostic cutoff
and loads from normal card init every boot. Exact guards/FIFO8/single-byte/full
safety, original RX and explicit restore/drain remain.18 module groups,16 helper
cases, exact firmware shell/startup and five transactions qualify offline.
The same48-epoch FFVI suite is prepared unchanged except destination and UART
boundary reports. Persistent hardware/gameplay and A7 savings remain pending.
[Fix and rollback](uart-persistent-fix.md), [retest](snes-uart-retest.md).
Earlier card/status paragraphs below are historical.

**Latest source research,2026-10-15:** GP32/GPM4 UART-family definitions name
status0x4000 TX pending and0x80 TX FIFO empty. Every status1 entry has pending;
only144 have empty, the bit the shipped ISR services. This is a concrete
source-backed TX-side lead, not yet isolated GPA7 causality: earlier state1
TX enables were clear and were not captured simultaneously. Six original-ARM
comparison/GIC getter/EOI checks pass; a one-word comparison does not clear the
already-disabled fixture. No hardware access, new probe install or rearm.
[Sources, rejected models and next correlation](uart-source-contract.md).

**Latest physical return / current card:** I: unarmed, marker consumed. UART
status1 captures31,345 IRQ19 entries with matching IRQ-counter growth:31,201
(99.54%) status0x531f select neither RX nor TX;144 TX-only, zero RX. All return
IRQ_HANDLED. No overflow/bypass; restoration/frozen capture/unload/exit0 pass.
Dominant ignored-status software path is established; electrical/enable-bit
origin and A7 cost remain unmeasured. Strict7,813-file archive, clean FAT,
7,803/7,804 prior files exact, with only stock swapfile changed; stock/ROM/progress verify.
No card writes/rearm or UART/core changes. Older statuses below are historical.
[Full return and source-contract question](uart-status-return.md).

**Current card:** I: armed for separate UART status1 from clean pushed0b90c2d.
Strict7,805-file archive,7,804 protected prior files/stock/ROM/progress and four
payloads/dispatcher/sole marker verify. FAT clean before/after payload/after arm.
Captures original entry status/branch selections; physical result pending.
Eject/boot, wait stock, leave30s, power down/return; absent stock after a minute,
power down/return without rearming. Previous card entries below are historical.
[Installation receipt and scope](uart-status-probe.md).

**Next diagnostic qualified:** UART status1 captures the original ISR entry
status and branch selections, with no extra status/FIFO reads or kernel-text
patches. Temporary verified action hook pins its module until exact restoration
and IRQ drain.12 compiled groups/40 equivalence cases and17 owner/firmware-shell
checks pass. Physical result and added A7 cost pending; this is not a fix.
Source must be pushed before separate one-shot installation; receipt follows.
[Scope and physical result contract](uart-status-probe.md).

**Latest return / card state:** UART state1 completes100 valid physical snapshots,
ordinary load/non-forced unload and wrapper exit0. IRQ19 remains6,756–7,323/s
across phases; all snapshots show controlb070/flags05, TX hardware/software
disabled, empty queue, no mismatch, RX unchanged and TX~83.55 bytes/s. Persistent
divergent-TX hypothesis is unsupported here; actual interrupt status and handler
cost remain unmeasured. I: unarmed/marker consumed;7,805 files archived, clean FAT,
7,795 protected prior files unchanged except stock swapfile, stock/ROM/progress
verified. No card writes, rearm or UART/core changes. Prior entries are historical.
[Full return and next observation](uart-state-return.md).

**Current card / latest physical result:** I: unarmed, marker consumed. Draw-order
passes36/36 regression windows, all18 contexts twice, plus4/4 candidate pricing
windows; Meteor and Rage032 now clean. All40 candidate runs preserve full frames,
exact PCM and complete valid pointers/reserve recovery. Minimum candidate reserve
1,704 frames. Raw/fixed-APU Meteor controls fail;44/48 suite epochs clean. Fixed
earlier Meteor saving0.54–0.62ms vs raw; Quasar warm regression0.45–0.56ms. APU
object stays identical, but boundary-only warm cost is about0.18–0.215ms. Preserve
candidate; no promotion with Quasar regression and20% headroom unmet. Strict7,797
files/1,937,074,272 bytes, clean FAT,85 exact payloads,7,357 prior files unchanged
except stock swapfile; stock/ROM/progress exact. No recoding/card writes/rearm.
[Full return and limits](snes-draw-order-return.md).

**Earlier installation:** draw-order1 installed separately and one-shot armed on I: from
clean pushed9ba664f. Strict7,359-file archive matches evaluated return;85 payloads
read back exact and7,358 prior files/stock/ROM/progress unchanged. FAT clean before
install/after payload/after arm.48 automatic epochs, no PC/phase/work observers;
all18 candidate contexts twice plus raw/fixed-APU/candidate Meteor/Quasar price
blocks. Net A7 saving and full reserve/recovery acceptance remain pending. Allow
20–25min, wait stock, power down/return. Older card statuses below are historical.
[Installation receipt and procedure](snes-draw-order-installation.md).

**Latest implementation:** general Mode1 highest-priority BG3-first candidate
qualified in fresh ordinary cores. Same unchanged APU source and byte-identical
non-LTO object in control/candidate,21 final SPC/DSP sizes identical; linked
addresses/layout may change.43,200 exact ordinary calls/all18,2,560 original
renderer pixel/depth/OBJ fixtures and8,400 state/resolution calls pass. Actual
48-epoch controller57,600 calls/native acquired-output/fault/retry/wrapper/ABI/
physical-mock rejection pass. User explicitly authorized installation after
validation; clean source/readiness pushed before guarded separate I: staging.
New net A7 saving and boundary cost remain unknown, measured by raw/control/
candidate price blocks; no production acceptance. Installation is recorded above.
[Implementation and cost contract](snes-draw-order.md).

**Prior PC return:** marker consumed before the draw-order installation. Unchanged-v3 PC
diagnostic ran all four epochs. Quasar clean twice; Meteor control completes
but first pointer drift532, sampled drift488/audio error509 calls. Sampler works:
613/1,333 active samples,583/1,333 valid-prefix counts; requested1ms delivers
about10ms CPU spacing, overruns explicit. Common heavy384–487 named PPU share
53.0%/46.5%, DSP/APU17.7%/26.8%, with mixed/other retained. These are coarse
counts, not exact prices. Warm observed thread-CPU disturbance+0.159/+0.105ms.
Meteor cumulative reserve loses2,076/2,075 frames before drift; Quasar retains
full valid histories and gains193 frames. Strict7,359-file archive, FAT clean,
88 exact payloads,7,224 protected prior files exact; only stock swapfile changes.
Stock/ROM/original progress verify; no emulator changes, card writes or rearm.
General priority/work avoidance remains the strongest lead, net A7 gain unknown.
Earlier card-status entries below record their historical state.
[Return and limits](snes-pc-profile-return.md).

**Prior PPU return:** marker consumed before the PC diagnostic rearm. All56
PPU epochs ran;16/18 contexts pass twice, Meteor/Rage032 still fail. Combined
Meteor warm-common CPU costs0.071–0.120ms more and drifts earlier than matched
v3. Bulk isolated heavy saving0.181–0.215ms, but both nominal1200-call Meteor
runs have pointer drift and fail.42/56 epochs clean,14 invalid,12 runner errors.
Clean FAT,91 payloads and protected stock/ROM/progress exact; only stock
swapfile changes. No card writes/rearm or emulator changes during evaluation.
[Results and decision](snes-ppu-test-return.md).

**Latest offline implementation:** general PPU refinements pass259,200 raw
graphics/PCM comparisons plus independent and native/resolution seams. Final
v5 includes OBJ/sparse/math/clipped/depth/bulk changes; row cache separate.
New A7 saving and remaining deficit unknown; I: untouched/unarmed. Physical
Meteor and production acceptance remain pending.
[Qualification and cost model](snes-ppu-refinements.md).

**Latest physical evaluation:** all40 spell-test epochs returned. Demand-v3 has
32/36 clean windows,16/18 contexts pass twice; remaining two share Meteor effect19.
Quasar passes both vs both failing controls,1.44–1.47ms matched recorded CPU
saving. Meteor improves1.09–1.10ms but still loses reserve/pointer integrity;
valid recorded CPU gap0.23–0.27ms above quota is not a guaranteed fix target.
Three nominal1200-call candidate completions have pointer drift and are invalid.
All32 clean epochs have full frames/PCM/valid trace and actual direct-output
counts. Strict6,721-file archive, clean FAT, exact payload/stock/ROM/progress;
marker consumed, I: unarmed. No emulator recoding or card writes. Production
20% margin remains unqualified. [Evaluation](snes-demand-spells-return.md).

**Current card status:** explicitly authorized demand-spells1 installed and
one-shot armed on I:. Fresh6,340-file archive;82 payloads read back,6,339 prior
retro files and original ROM/progress exact. Clean FAT before/after payload/
after arm.40 automatic epochs across18 contexts with Meteor/Quasar controls;
physical result pending, production gate false. Frozen preparation documents
remain historical receipts. [Current boot sequence](snes-demand-spells-installation.md).

**Next physical spell test, prepared only:** fresh40-epoch demand-spells1 suite
uses18 archived contexts twice, plus matched reference controls on unresolved
Meteor/Quasar. No late-game manual save needed. Actual ARM controller48,000 calls,
all requested effect properties, native acquired-output/fault/retry/drain/deficit,
wrapper/ABI and archive reporter guards qualify offline. Direct/copy metrics
persisted; no phase timing or frequency pinning. No card install/rearm/change.
[Ready test](snes-demand-spells.md). Physical acceptance remains pending.

**Latest returned demand-v3 evidence,2026-10-14:** opening-scene manual run;
Ben reports Confuser worked fine and cannot test Ultima/Holy/etc.3,952 full
frames at59.995 active calls/s; no logged errors/underruns, exact converted/
accepted PCM, minimum reported running reserve2,028 frames. Core wall mean
11.266ms; distinct recorded CPU-region sum11.660ms/call, not worst-effect or
complete-system headroom. Maximum core wall25.076ms; coarse histogram9–18
over nominal quota with no logged starvation. Strict archive6,340 files, clean
FAT, exact candidate/stock/ROM/original progress; only prior stock swapfile changed.
One-shot consumed; card remains unarmed, no writes/rearm. No matched savings,
late-game physical coverage or production promotion. [Return](snes-demand-gameplay-return.md).

**Latest card status,2026-10-14:** explicitly authorized demand-v3 manual
gameplay candidate installed separately at I:/retro/snes-demand-gameplay1 and
one-shot armed. Strict archive6317 files; nine payloads read back,6316 protected
retro files and ROM exact, clean FAT before/after payload/after arm. Production
core, adapter, boot hook and original progress unchanged. Latest separate state
payload retained with new identity header; native/direct-output, actual wrapper
and2400 latest-progress exact comparisons pass offline. Physical input/display/
audio/coherency and A7 saving remain PENDING, production gate false. The72-epoch
automatic plan is not armed. [Install and test](snes-demand-gameplay.md).

**Latest offline implementation,2026-10-14:** fresh shared8/16-tile/window
geometry, strict VRAM DMA bookkeeping, exact ring/brightness/OAM/selection/palette
cleanup and retained owned output. Combined v3 reuses qualified fusion/alignment;
302400 raw original-command comparisons pass across18 contexts. Quasar's570
shared BG1 main cells are already hidden; new clip guard removes tile setup/
2280 descriptor-read bytes, not another4410 index rows. Aggregate depth vectors
remain5319. Original/reference and prior candidate trees are hash-protected.
Synthetic extended-height baseline-vs-identical-baseline state divergence exposes
stale HDMA host-base leakage; common test-only pointer initialization isolates
output migration, with no field masking or final-core HDMA change. Native/FIFO
and resolution/state seams pass within their documented boundaries. New A7
savings, chunk coherency, complete healthy reserve and production acceptance
remain unknown. No card access, installation or rearm.
[Implementation and evidence](snes-demand-optimization.md).

**Architecture census, current offline evidence:**28800 exact replay calls in
three observer iterations; no card access/rearm/optimization. Heavy Meteor math
overwritten2250/40528 pixels(5.55%), Quasar2792.4/47493.3(5.88%). Plain RGB overdraw
larger; simple deferred-only math would add metadata and survivor RGB traffic.
Shared warm source rows3094/4410, but decoded indices already cached and hidden
row elimination may overlap. Installed global palette cache3840 bytes, not old
36KiB RGB cache; installed backdrop bulk NEON, scalar tail0-7 pixels/span.
Strict DMA spans and8-row no-recipient entries occur at peaks; unnecessary OBJ
rebuild/full-width clip populations are zero there. One brightness0 rebuild per
call suggests zero-fill specialization. Ring copy fragmentation real but small
on average. Source work counts do not price A7 saving; depth-init counter is a
whole-row upper estimate for clipped fills, not exact bus traffic.
[Evidence and ranking](snes-architecture-populations.md).

**Quick profile return, current:** archive6317 files/1,657,276,489 bytes, clean
FAT,18 payloads and protected boot/core/ROM/progress verify. All four epochs end
with PCM errno77;115 phase samples. PPU grows3.32->7.91ms Meteor and3.32->7.04ms
Quasar,~87% of corresponding main-call growth. Sampled calls cost~1.3ms more than
controls; do not calibrate it away. Controls need~1.31/0.80ms deadline saving or
4.65/4.14ms for20% margin. Video callback~0.82-0.86ms is outside PPU/APU; audio
publication is only partly nested, residual includes port-driven SPC. Prioritize
shared PPU row/mask/clip work, exact frame-copy improvements, then measured inner
CPU/SPC/DSP optimization. Quasar profile truncates before former worst508-529;
no stable effect or hardware-limit proof. I: unarmed, no writes/rearm/builds.
[Return analysis](snes-quick-profile-return.md).

**Shared scalar/NEON policy, design only:** classify format/layout/operation
once per safe segment, reuse masks, and select sparse versus dense payload
using measured per-class crossover costs. Installed full-width clipped plain/
add bodies lack vector memory/mask/gather operations; eligible normalization
needs count/bounds/state proof. Opaque OBJ depth merge is another distinct gap.
Existing sole-layer traces have zero empty hits: no credit for an added empty
guard there. Current peak sparse opportunities imply1.13-1.16us/hit for all of
Meteor's20% margin before guards; these are required prices, not measured ones.
No code/build/replay/card change. [Design and measurement gaps](snes-ppu-scalar-neon-selection.md).

**Combined1 return, current:** private archive6249 files/1650726005 bytes;
clean FAT,57 payloads and protected boot/core/ROM/progress verify, marker absent.
All48 attempted,21 full windows and27 errno77 native PCM failures. Latest6/8
contexts complete twice; Meteor/Quasar fail twice. Distinct-thread CPU sums
avoid conservative service proxy overlap: worst16 means17.85-17.97ms Meteor,
17.41-17.46ms Quasar.20% target needs4.50-4.62ms and4.06-4.11ms further saving
before uncounted costs; no hardware-limit proof. Existing replay logs locate
later Quasar peaks with roughly doubled OBJ row activity. Consider state-based
scalar/NEON BG/OBJ backend design; current code already uses native NEON.
Analysis only: no recoding/build/card writes/rearm. Historical pending statuses
below are superseded. [Evidence and design](snes-combined-return-and-ppu-design.md).

**Current Window2 status and offline tool fusion:** all three combined1 test
cores already include ability2's generalized scanline window patch. Older
uninstalled statements below describe earlier prototypes. Production remains
unpromoted;78.97% fewer renderer entries never meant78.97% total CPU saving.
New fusion combines shared band/palette decisions, reused depth results, sparse
stores and selected4bpp rejection. Quasar4410 fewer index rows/heavy call;
Meteor3978.5625 sparse rows retained. Visible-result veto bounds Terrato probing
in the replay, with an explicit loss of some hidden-row elimination.90000 exact
replay comparisons pass. Policy/ABI/cache costs and net A7 saving unmeasured;
no card access or change to staged test. [Details](snes-fused-toolbox.md).

**Latest Meteor/Quasar C workback, offline:** exact row census finds8182 vs741
partial rows. Meteor's dominant merges are plain, with3978.5625 sparse one/two-
pixel candidate hits versus132 Quasar. Exact selective scalar stores, signed
mask widening and plain-state snapshots qualified; broader snapshots retained
as unpriced math register-pressure risk. Quasar's mainBG2 plain4410 hidden rows
instead suggest earlier4bpp rejection; observer probe hits570/849 vs90.3125/2743
Meteor.18000 replay calls plus387072 scalar tile and32768 canonical-mask checks;
no A7 saving or hardware limit inferred. Current I: test unchanged, physical
logs pending. [Workback and conditional budget](snes-meteor-quasar-partial-workback.md).

**Current combined1 A7 measurement armed on I:** archive5,834 files first;
fullpaths1 attempted100 runs,55 runtime failures. Prior combination completed
five/eight failure contexts in both repeats; Holy/Meteor/Quasar still fail.
Measured combination gains are non-additive and supersede optimistic transfer
forecasts. [Returned A7 evidence](snes-fullpaths-return.md).

Latest all-paths core is separately staged with original and prior controls:
48 automatic runs,8 contexts,2 reversed orders, every frame/audio retained.
Final workerCPU/PCM accounting included, diagnostic writes after worker joins.
Offline qualification passes;57 installed payloads independently read back,
5,833 protected files unchanged, original ROM/production unchanged, FAT clean.
Cold boot, no B; allow20-25min, six appearances per effect. Actual new A7 savings
and headroom pending; production gate false. [Design](snes-combined-measurement.md),
[instructions](snes-combined-test.txt). Statuses below describe earlier stages.

**Newest shared C candidate, offline:** constant-mode bands amortize tile-call
setup and palette work across all eight failing contexts. Meteor8,208 old cell
dispatches become332 band calls; every case has substantial eligibility. Final
v3 exact replay/scalar/palette oracles pass and emitted math stays inline.
Actual A7 net saving, added cache/spill/band cost and whole-effect headroom remain
unmeasured. No card access or change to fullpaths1. Generic row-call prototype is
a retained negative design. [Shared-path analysis](snes-common-renderer.md).

**Newest offline Pearl analysis:** early rejection removes 4,763 wholly hidden
tile preambles; a separate sole-BG3 subscreen producer accelerates 4,569 opaque
rows. Source census and independent original-output fixtures support bounded
correctness; no new A7 time or guarantee of 20% headroom. Flat-color bands and
shared BG1/BG2 production do not apply to this Pearl state. No card access or
change to the armed measurement. [Workback and researched alternatives](snes-pearl-workback.md).

**Current 2026-10-13 measurement staging:** I: is armed for fullpaths1, a separate
100-run crossover of baseline, three individual paths and their combination.
Every frame retained; ten valid-target contexts, two reversed orders, RAM records
and explicit pacing/worker accounting. New combination/controller/native/wrapper
checks pass offline; new A7 savings and headroom remain pending. Fresh 5,021-file
archive, 5,020 protected old files, 91 verified payloads, final FAT clean.
Production gate false. Earlier unarmed claims below describe earlier returns.
[Measurement contract](snes-fullpaths-measurement.md), [instructions](snes-fullpaths-test.txt).

**Latest 2026-10-13 offline work:** every frame remains required; no measured
lower bound proves a hardware limit. Three separate full-fidelity mechanisms
pass pixels/PCM/state qualification; fixed-row batching also passes 406 bounded
overlays and independent clipped-tile checks that caught an earlier local bug.
Aligned ability2 tails require up to 5.354 ms saving for a proposed 20% capacity
margin. Counts are exact; new A7 savings and broad natural-context coverage are
unknown. No card writes/rearm; production gate false.
[Calculations and evidence boundaries](snes-full-fidelity-paths.md).

**Latest2026-10-13:** [ability3 returned](snes-ability3-return.md):same6/18
complete and12 native SETUP/errno77 failures. Fixed-math reuse does not close
the remaining0.493–1.942ms tail deficits; small gains resemble control variation,
and some cases regress. No row/cache unit prices inferred.5,021 files archived,
79 payloads and4,811 protected prior files verify, only swap differs, FAT clean.
I: unarmed,0 writes, next boot stock. Ability2 remains baseline; ability3 is a
measured negative result. Older arming/pending claims below are superseded.

**Latest2026-10-13:** [ability2 return](snes-ability2-return.md) verifies4,813
files and clean FAT.6/18 complete;12 native SETUP/errno77 failures remain.
Aligned net A7 CPU savings1.880/1.740/2.012/2.572ms Holy/Meteor/Ultima/GrandTrain;
Ultima/GrandTrain now complete, Bio Blast/Confuser remain clean. No C crash
retained. [Ability3](snes-ability3.md) fixed-math cache is exact offline across
18 contexts plus scalar cache/memory oracles; new A7 saving unknown. Separate
experimental ability3 armed on healthy I:,79 payloads and4,812 protected prior
files verify; production gate false. Earlier ability2 arming
and unpriced whole-candidate saving statements are superseded by this return.

**Current staging2026-10-13:** [ability2 regression](snes-ability-regression.md)
is armed on I:,18 automatic cases (~6–7 minutes) with a separate counter-free
generalized Window2 core. Returned-state counters identify removable setup in
Holy/Meteor/Ultima/GrandTrain; seven effects have unchanged work in failed tails.
48,000 offline exact calls and all18 actual-runner windows pass; A7 savings
remain unpriced. Fresh4,605-file archive,4,604 protected files,79 verified
payloads and clean FAT preserve production/progress. Experimental only;
production gate false. Older unarmed statements describe the pre-install return.

**Current return2026-10-13:** [ability1 physical sweep](snes-ability-suite-return.md)
attempts400 cases;376 complete full windows and24 fail with native PCM errno77,
grouped into11 observed effects. Bio Blast/Confuser complete; Siren/Bahamut/
Carbunkl fail. Holy/Meteor late steps require~2.5–3.0ms saving against16.688ms.
All Rage/Dance selections verify;32 completed Rage cases lack requested spell
properties and remain a coverage gap. Original progress/payload/FAT verify;
4,605 files archived, I: unarmed,0 writes. Existing generalized renderer passes
11 newly archived contexts offline; measured candidate A7 savings still absent.
Historical arming/pending states below are superseded by this return.

**Current staging2026-10-12:** [automated ability1](snes-ability-suite.md) is
armed on I:, following a complete577-file archive and clean FAT.400 independent
valid-target contexts reuse the successful Confuser core;576 existing files and
original progress remain unchanged. Native/wrapper seams and149 offline contexts
are checked; no physical results or new measured renderer savings yet.
Older unarmed statements below describe the returned pre-install state.

**Latest evidence2026-10-12:** [Confuser gameplay return](snes-confuser-gameplay-return.md)
completes7,119 full-render calls with lossless PCM accounting, zero errors,
59.994 active calls/sec and clean exit; user reports two successful fights.
Archive/FAT/protected progress verify; I: is unarmed. This is one manual session,
not universal effect qualification or measured incremental prices.
[Systematic offline screen](ff6-effect-safety-screen.md) passes406 animation
records on current/generalized windows and567,000 total comparisons. The new
multiple-background/irrelevant Window2 fix remains offline; no card changes or
A7 speed claim. El Nino/glow/Mode7 and broader contexts remain to measure.
Dated results below preserve historical gate/return states, not current arming.

**Offline update2026-10-11:** [creative renderer hypotheses](bio-blast-clever-renderer.md)
find8,341 removed plain tile calls/effect frame hidden by prior row counters.
Palette tables/direct NEON and prefix validity pass full-effect/broader output
checks. The A7 installation gate remains NOT MET; no new hardware measurements
or card changes. Earlier partial batching verdicts do not price this dispatch
component or the new palette mechanism.

Evidence collected on one DIIUM D-R35 through 2026-10-10. **Observed** means returned device data or exact binary/source evidence. **Inferred** means supported but not a direct census or measurement. Unknowns remain explicit. Evidence filenames and hashes are indexed in [the evidence manifest](../evidence/manifest.json). Dated entries below preserve earlier investigation states; the latest result supersedes their pending statuses.

**Current boot/storage state:** [both Vesper screens are installed and verified](vesper-static-firmware-update.md): the user accepts Vesper static -> Vesper animation -> stock launcher, and two complete 8 MiB reads match expected SHA256 `509cdc305deca2654fbf48184eb16d523b4b6cae0effffc4a3cba6845622d9fd` byte for byte. Original normal SD init restored; stock/progress and prior reader profiles unchanged, FAT clean. [Cost1 has returned](snes-a7-cost-return.md); every test is unarmed and Code.bkp is absent. External write recovery unqualified; audio unresolved.

**Current A7 measurement result:** [Cost1 return](snes-a7-cost-return.md) retains
13 physical failures, before dense frame320. Partial warm prices give2.179us
setup/entry,0.1052us row payload and114.6us short helper cost per call; the
conditional model loses32.9us, leaving1.547ms of the late-call floor. It does not
qualify complete e/r/b. Deep phase clocks add9.294ms CPU in frame277; no timer
calibration is subtracted. Native quota is99.9994..100%, trusted reserve erodes,
then terminal pointer excess384/SETUP77 recurs. Archive60+49+67 files,141
protected hashes and clean FAT verify;0 card writes, no build/install/rearm.
Long candidate spans/cache interactions and full effect recovery remain absent.

**Focus1 production-path baseline:** [Focus1 returned with the Bio Blast audio failure](snes-focus-1-return.md).
The unchanged1.19 core accepts38,480.644 frames/sec against44,100Hz near failure.
Six phase samples show PPU CPU5.741 ->8.904ms while APU-inclusive stays4.529..4.898ms.
Late ordinary calls average17.991ms wall /16.725ms CPU plus0.211ms admission.
Emulated358,416 master clocks/call predict534.688 native /735.948 sink frames;
actual native average534.650 is consistent with that quota. Complete effect
onset/recovery and candidate A7 unit costs remain unmeasured. The window patch
fails the five-condition prediction gate.60 runtime/progress and49 lab files,
all58 prior files and12 unchanged progress files verify; FAT clean, no card
writes or rearm. B/display teardown/wrapper copies complete. The unexplained
three128-frame pointer increments and SETUP/EBADFD mechanism remain unresolved.

**Current cause map:** [ROM reconstruction and window experiment](ff6-bio-blast-cause-map.md)
byte-match the entire owner ROM and expose103,538 native instruction addresses
in private C.178 wave copy-kernel executions match the semantic model. In replay
frame320, scroll writes trigger zero pending-render flushes; circular window
edges trigger123. A separate per-row BG1 window patch passes an independent
524,288-state clip oracle and3,600 frame comparisons, including full Bio Blast.
Effect PPU update entries fall78.97% while color-row materializations rise34.58%.
This narrows a code-level inefficiency, not the exact vendor audio failure.
Candidate remains private/instrumented and uninstalled; no A7 speed or audio
acceptance inferred from work counts.

**Current measurement:** [cost1 suite](snes-a7-cost-suite.md) is staged after a fresh60-file/49-lab archive,141 protected hash checks and clean FAT. A separate baseline diagnostic measures setup, color payload, window helpers, frequency and complete PCM history in aligned replay. Sparse row sampling and a dense cross-check expose observer costs; no QEMU timings or work-count reduction become A7 evidence. Original production core/adapter/progress remain exact. Physical unit costs and candidate longer-span/cache coverage remain pending.

## Platform identity

| Property | Finding | Boundary |
|---|---|---|
| OS | Linux 4.19.128, Buildroot 2020.02, glibc 2.30, ARM hard-float | Not Android; `/system` alone does not imply Android |
| CPU | One Cortex-A7 r0p5, ARMv7, NEON, VFPv4/D32, integer divide | Exact Generalplus silicon SKU unknown |
| Device tree | Generalplus EMU Board, GPA7XXXA family | GPA7740A is a candidate relative, not identified silicon |
| CPU frequency | DT declares 666,000,000 Hz | Live/sustained CPU, DDR and bus clocks unmeasured |
| Memory | 48 MiB boot RAM plus 16 MiB chunk reservation; Linux MemTotal 43,120 KiB | Consistent with 64 MiB arrangement, not physical RAM census |
| Reserved region | Chunk memory at physical 0x03000000–0x03ffffff | CPU cache policy and maintenance contract not established |
| Display | Exported 640×480, lcd1_mipi_NV3051F | Physical panel cadence not measured |
| Sound | `/dev/dsp` (14:3), `/dev/snd/pcmC0D0p` (116:16), controlC0 and ALSA timer nodes | 1.10 starts 44100Hz/128-period/3712-buffer PCM in two attempts, then WRITEI fails; sustained native continuity unqualified; `/proc/asound` absent |
| GPU | `vivante,gc` DT node exists | No working galcore/runtime/device established |

One CPU means display/I/O threads can overlap peripheral waits, but cannot add emulation compute capacity. The vendor runtime's gameplay memory headroom was tight. Configured 256 MiB swap is not physical RAM; sampled vrtemu VmSwap was zero and swap use was stable, so ongoing swap thrash was not demonstrated.

The [1.15 return](snes-mvp-1.15-return.md) measures ordinary main-thread CPU
about18ms and wall19.3–19.5ms in the restored scene, before loop/platform work.
Sampled inclusive PPU cost is about10ms; admission waits about0.18ms. Snapshot
loads succeed, then production falls behind. First-launch detailed history is
lost across retries, so its specific cause remains unknown.

Exact local replay finds214 pending fixed-color `$2132` flushes per frame with
no effective color change. The [1.16 repair](snes-mvp-1.16.md) reduces PPU update
jobs217–223 to4–10 while preserving tile rows and exact output. This is a work
census and correctness result. Its physical return now establishes one sustained
near60-call/sec session; cold-start reliability and effect fidelity remain pending.

cpufreq, thermal/cache inventory and clock summary were absent in tested locations. Software perf task-clock worked; hardware cycles/instructions/branch/L1/L2 counters returned ENOENT and no PMU DT node was established. Cache sizes from a related chip specification must not be promoted to this device's measured properties.

## Runtime and storage

The October9 [read-only FAT re-verification](fat-verification-2026-10-09.md)
corroborates the latest return's damage: CHKDSK repeats invalid backup clusters
and lost chains, while independent reads fail with Windows1392 on the same
entries. Ben subsequently approved [repair/recovery](fat-recovery-2026-10-09.md):
healthy checks now pass,14 chains survive privately and the actual1.18 fault
records are recovered. All412 readable files survived repair; verified pre-test
SRAM replaces the empty current file. Neither audio causality nor defective flash
hardware is established. At that recovery boundary splash was not installed
and both tests were unarmed; current boot and test state is recorded above.

The2026-10-05 [lab2 contract review](platform-lab2.md) identifies the exact
scaler/flip command values and argument shapes. In particular,0x80045004 gets
scalar3000, not a pointer justified by ioctl direction bits. Status is a bitmask;
FRAME_DONE=2, A_DONE=4 and B_DONE=8 are recovered names, not a qualified hardware
queue. The [lab2 return](platform-lab-2-return.md) records actual configuration/
output addresses, status, readiness and per-call timing. All 973 successful
statuses are 6; the ten-sleep fallback never runs in this workload.

Observed route:

```text
internal Linux -> SD retro/init -> main supervisor -> vrtemu menu/host
               -> selected libretro core -> frontend callbacks -> driver.so
               -> chunk memory / display / scaler / OSS devices
```

`/media/sdcardb1` is the card; `/usr/retro` is its active runtime view. The SD contains executable software as well as games. `main` is a small supervisor; `vrtemu` is the host and includes bundled libraries, not RetroArch. Numbered folder `002` is observed SNES/SFC and `003` NES/FC. Other category numbers were not guessed from empty directories.

## Two essential boot/input discoveries

The boot animation remains a display owner until its marker handshake completes. It can overwrite the replacement UI during cleanup. [The exact handoff](boot-and-hardware-contracts.md#splash-handoff) is required before InitVFB.

The stock GPIO decoder emits native masks, which must be interpreted by the final libretro callback table. **GPIO200/201/202/203 are Up/Down/Left/Right**, not Up/Left/Right/Down. An early review got this wrong; the source and independent fixture now use the complete translation.

## Clock failure: measured and repaired in our runtime

A device startup probe returned:

```text
direct kernel CLOCK_MONOTONIC:    8.361471000 s
libc CLOCK_MONOTONIC:           447.327424168 s
direct kernel CLOCK_BOOTTIME:     8.361507000 s
```

Earlier input-loop snapshots showed the main thread stuck in the same absolute `clock_nanosleep` six seconds apart. The intended 8 ms delay was based on a disagreeing libc timestamp. Our timing layer bypasses the libc/vDSO fast path for scheduling, calculates a relative remaining duration, and recomputes after interruption. Launcher/game/state loading then worked on-device. This proves the discrepancy and a working userspace repair; the exact kernel/vDSO clocksource defect has not been recovered. Other firmware users of libc clocks need their own validation.

Lab2 separately establishes coarse **wake timing**: 1/2/5ms requests through
libc nanosleep, direct kernel clock_nanosleep, timeout-only poll and timerfd have
cell means 9.844–10.003ms, idle/loaded and with 50us/1ns slack. Kernel getres and
timer-list bases report 10ms. Direct syscalls/timerfd/slack reduction do not repair
these short waits. Audio readiness wakes around 2.77ms in one transport; use
device progress events for refill/admission. Exact CONFIG_HZ/HIGH_RES_TIMERS are
unknown; fine timestamp hardware does not establish high-resolution user waits.

## Display and scaler

Normal heap RGB565 data passed to the vendor scaler produced corruption in earlier tests. Owned chunk-memory buffers, compact pitch and completion-aware reuse fixed it. An apparently clean pause-menu preview was not proof live frame ownership was correct.

Driver DWARF exposes `vfb.c` and `driver.c`, 37 recovered types and 32 functions. It identifies an SDK GCC 9.3 Cortex-A7/NEON/VFPv4 hard-float build. `gpPScalerPara_s` is 228 bytes; queue-related fields exist, but do not establish a usable continuous queue contract.

`PScaleRun` performs open/configure/start/status/stop/close per job. Its recovered not-done fallback sleeps ten times for 1ms without rechecking status; avoidable delay is a concrete lead, not the proven cause of a returned spike. The real asynchronous `ScaleDisplayThread` is already in driver.so. A same-named vrtemu function is a stub. Stock releases its source/pending flag after DrawVFB and before FlipVFB; MVP1.5 releases only after both. Separating source completion from scanout and using an ordered bounded queue is proposed. A persistent fd or A/B hardware queue is not yet an implemented or proven speed improvement.

Compact `width*2` RGB565 pitch avoids a known row repack. Direct core drawing into uncached chunk memory may lose CPU efficiency; removing a copy is not automatically faster. Scaler/PPU IRQ counts are not panel refresh measurements.

Lab2's 960 matched 256×224 scaler jobs average 2.261–2.287ms open-through-close,
including 1.874–1.891ms in the scalar3000 wait and 0.361–0.372ms in other syscall
brackets. All statuses include FRAME_DONE. Display wait averages 10.46–11.82ms,
including native notice jobs; the worker overlaps production, so these are not
additive core CPU costs. Output-A alternates two addresses; output-B and queue/
drop flags stay zero. Continuous A/B operation and panel cadence remain unknown.

## Audio and SNES frame budget

Tested Plus reports 32,040 Hz native audio and 59.922743404 FPS. Stock and MVP
through1.8 use 44,100 Hz stereo S16_LE.1.9 prefers negotiated native32040Hz and
bypasses conversion when accepted; other accepted rates retain continuous
fractional resampling. A fixed735-sample/44.1-kHz policy is not the core's timing
contract. Native settings remain physically unqualified.

Stock `sound_driver_playframe` has **void** return type in DWARF. A tailcalled write register is not a supported integer-return API. Our runtime owns nonblocking OSS writes and preserves all unaccepted frames across partial/EAGAIN writes. Concatenated PCM sounding clean on a PC does not preserve wall-clock submission gaps or prove absence of device underruns.

Upstream Linux 4.19 OSS source already describes accepted partial-fragment
staging outside GETODELAY. POST starts without flushing that tail; SYNC flushes/
drains and RESET discards. Lab2 accepts every target byte but still has accounting
residue at zero-delay shutdown, so its fade/drain cannot qualify silent endings.
The user also hears clicks during tests. Native ALSA supplies a documented
alternative with explicit parameters, priming, readiness and stream state;
matching vendor behavior remains to be qualified. See [interface research](platform-interface-research.md).

FF6 map scenes clicked even with the same music that was clean in the party menu. Speakers/headphones/ground-loop-isolator tests did not identify an analog-only issue. ROM/APU comparisons and write audits did not establish corruption or simple lost partial writes as the cause.

v9 normal core calls averaged 19.958 ms wall time versus 6.752 ms with internal rendering disabled. The native frame budget is about 16.688 ms. These are callback/preemption-inclusive wall measurements, not isolated PPU CPU attribution. v10's mixed listening test held about 5.012% of drawings and sounded clean; that percentage is not a 5% CPU deficit. Expensive scenes are disproportionate. v11/MVP through1.5 retain adaptive internal drawing suppression while keeping emulation/audio running.

The MVP 1.4 returned session ran 2,465 steps with 749 held drawings, 1,716 video submissions, two pauses and no write errors. It demonstrates function; it is not a controlled speed comparison.

MVP1.5 physically confirms all four directions, game start and imported state
loading. The [returned report](../evidence/2026-10-04/snes-mvp-1.5/last-session.txt)
contains 23,872 calls, 2,826 held drawings (11.838%) and 21,046 video submissions.
Mean core-call wall14.591ms/CPU13.230ms includes callbacks and held calls;
p95[19,20)ms, p99[21,22)ms, maximum40.844ms. Video callbacks averaged1.893ms per
submission and reached19.713ms. Zero write errors; software-ring peak2795/8192;
sampled device queue1024–2048 frames. Brief starvation and physical frame
presentation remain uncounted. The user heard occasional lag and rare random
normal-play crackles in story/map. No assigned cause or full-render speed claim.

The original Plus publishes video before completed audio, so a slow video callback
also delays PCM delivery. The host polls GPIO twice per core call. The pinned
tile/color implementation is predominantly scalar even though compiler flags
permit NEON; some DSP paths already contain compiler-generated SIMD. A tailored
renderer and corrected host ownership are proposed in the
[full-speed plan](full-speed-snes-plan.md), with exact output retained.

[MVP1.6](snes-mvp-1.6.md) implements A7 ordinary2/4bpp tile/color kernels,
audio-first independent delivery, three-source ordered display queuing and
full rendering without adaptive holds. Local exact pixel/native-PCM comparisons
pass1200 frames, including the latest private snapshot; independent scalar color
checks and actual FIFO/transport seams pass. It is installed/armed with stock,
hook and original progress preserved. Its physical run failed: very choppy
sound, slow movement, clean-looking graphics and whole-device power-off. The
returned one-shot is consumed; startup and early thread snapshots survive, but
the final report is stale 1.5 data. Early process RSS is about 12 MiB with zero
swap; neither OOM, watchdog expiry nor a particular shutdown cause is proven.
See the [failure review](snes-mvp-1.6-failure.md). Do not re-arm it unchanged.
Mode7/clipped/backdrop paths, persistent scaler and audio-cursor timing remain
unchanged/unqualified as documented; no speedup is inferred from QEMU.

Stock boot was subsequently confirmed by the user. The authorized
[MVP1.7 logging retry](snes-mvp-1.7.md) was installed and armed with the exact
same core and pipeline. It adds fresh session/phase progress and bounded
persisted thread/kernel/memory/helper data plus instrumentation-duration
accounting. The [physical return](snes-mvp-1.7-return.md) reaches a Save Point
and normal save/exit without a crash, but remains laggy; FF6's party menu helps
partially. Fresh 7,068 calls have zero holds and roughly54.63 calls/sec active
loop throughput, mean core wall15.384ms/CPU13.986ms, p95[21,22)ms and
31.08% definitely over budget. PCM accounting is complete, while sampled empty
device queue and71.280ms write gap leave starvation risk. Stock/new private
progress are preserved, card unarmed. Missing head prevented system CPU/memory/
IRQ collection; the attempted sed replacement also fails on firmware, as the
1.8 return later establishes. Current source uses shell builtins and tests
with both commands absent. Display
worker waits overlap producer work and do not establish a scaler-only deficit.

## Forward A7 renderer build

[MVP1.8](snes-mvp-1.8.md) is the forward A7 build requested after that return.
Source/disassembly establish specialized tile modes, deinterleaved palettes and
vector backdrop/window spans. Exact pixels/PCM/state and clipping checks pass;
device speedup is not established. A reversed backdrop interval caught by the
real intro must be clamped before unsigned vector counts. Gameplay shell work
is reduced to one platform capture plus small30-second checkpoints without
global sync. Continue uses the new preserved Save Point SRAM; the separately
migrated snapshot remains older progress. The1.6 shutdown cause remains open.

The [1.8 return](snes-mvp-1.8-return.md) records clicking and confirmed whole-device
power-off. A fresh previous checkpoint has1,648 calls, zero holds and about
57.93 calls/sec of active-loop time, mean core wall13.33ms and audio-lead wait
3.00ms/call. PCM accounting balances, but a sampled empty device queue and40.004ms
maximum accepted-write gap leave starvation risk. Latest checkpoint/tails are
empty and the final report is stale1.7; neither crash time nor shutdown cause
is established. All19 existing private files and stock/hook hashes are intact;
card unarmed. Firmware lacks sed as well as head. Source capture is repaired
but not installed. The exact returned core passes10,000 output-equivalence
frames; this does not prove physical speed or system stability. Next work is
bounded audio-headroom production and durable targeted crash records.

## UART investigation and its negative result

**Subsequent preflight preparation:** [snapshot observer](uart-state-preflight.md)
now passes27 offline checks against the reconstructed observed module ABI and
the actual kernel relocator. It takes control/software-state snapshots without
handler replacement, UART writes or status/FIFO reads. Full vendor source remains
unlocated; first physical load/read/unload, live cause and IRQ cost remain pending.

**October14 follow-up:** [exact archived kernel research](uart-kernel-investigation.md)
confirms the latest draw-order suite still averages about6,921 IRQ19/s. Actual
ARM-code fixtures reproduce a conditional TX-enable/software-flag mismatch that
survives empty interrupts, plus literal-zero PutChar output and unconditional
IRQ_HANDLED for unrecognized status. Live triggering state and CPU cost remain
unproven. Decoded symbols/dispatch lack tracing and IRQ-time paths; an ABI-qualified
observer is specified but not built. This is offline research, with no card or
kernel changes. The historical redirection result below retains its narrow scope.

The kernel identifies `c0070000.uart`, ttyS0, IRQ19 (GIC hwirq69), primary console. Runtime v2 saw about 6,968 IRQ/s and 85.61 reported TX bytes/s. v3 redirected both host/supervisor stdout/stderr to `/dev/null`, but still saw about 6,953 IRQ/s, similar comparable high-load CPU phases, and unchanged perceived behavior.

This rules down ordinary stdout/stderr redirection as a useful performance fix for that test. FD10/FD11 remained `/dev/console`; kernel/polling console writes and the actual interrupt source/cost remain unresolved. Interrupt count times a guessed handler duration is not measured CPU cost.

`ignore_loglevel=N`, printk `7 4 1 7`. Level-7 scaler clock messages remain in the ring. About 239–240 messages/s, often grouped in six, do not prove messages-per-frame or panel cadence. The analyzer's old regex confused source-line `[247]` with a timestamp; corrected analysis anchors timestamps at line start.

## Access and remaining unknowns

[Hardware lab1 returned](platform-lab-1-return.md) with normal stock handoff,
240/240 completions per display phase and buffered sound under12ms CPU load.
NEON beats its scalar tile fixture; this color cache loses.5ms deadline lateness
averages5.48ms. Negative GETOSPACE and non-mmap OSS staging require care before
using counters as a clock. Lab2 resolves the short-wait/slack question above.
Both short synthetic runs prove neither full-game speed nor a shutdown fix.
Lab2's four controllers complete 240/240 drawings each, but occasional 28ms CPU
bursts overrun nominal queue lead. A 23.22ms queue at 44100Hz cannot bridge a
roughly 30ms production blackout. One coherent PCM owner, a playable reserve
and earlier correctly synchronized audio publication are the next source-based
runtime work. Card unarmed; no new game build installed.

[MVP1.9](snes-mvp-1.9.md) now implements the researched native PCM path and one
coherent production owner. Explicit64ms priming, device/event admission, bounded
drain/faults and native-rate bypass replace split OSS/timer gates. Already-mixed
PCM publishes at existing in-frame APU synchronization points;1200 exact-output
frames pass,1196 with multiple earlier batches. Independent ARM32 and actual
owner fixtures qualify software contracts, not vendor settings or handheld
speed. The1.9 return accepts44100Hz/128-period/3712-buffer and2823 priming
frames, then EBADFD before emulation. No performance inference follows. The
reported PREPARED state is a prewrite sample; exact failure operation/state is
missing.1.10 fixes state-aware startup and retains precise failure diagnostics.
Its independent ARM fixtures cover automatic and explicit START, invalid
states and parameter mismatch. Native audible playback/consumption and
full-render/stability acceptance remain pending. See [return](snes-mvp-1.9-return.md)
and [repair](snes-mvp-1.10.md). The
[capability roadmap](hardware-capability-roadmap.md) keeps wider opportunities
in view; no current evidence establishes maximum attainable performance.

Readable kallsyms supplied real addresses. Built-in-module entries are not exported loadable `.ko` files. `/proc/mtd` had no registered partitions; `/proc/kcore` returned ENOENT. No kernel-text recovery, flash rewrite, MMIO experiment or `/dev/mem` fallback was performed.

Open questions include actual clocks/cache/DRAM behavior, scaler completion/release identity, native PCM consumption/positions and alternate configurations, physical panel cadence, IRQ19 handler duration/source, battery/suspend behavior, and sustained per-game performance. Lab2's two probed tracefs paths, clk_summary and proc/config.gz return ENOENT; no IRQ duration was measured. Source research should establish standard contracts before physical tests qualify remaining vendor behavior and real game timing.

## Native PCM 1.10 return and 1.11 software correction

Both 1.10 attempts start playback with 44100Hz/128-period/3712-buffer, then WRITEI
returns EBADFD after 72/605 calls. Software high 2823/8192 and 705 remaining frames
rule out the UI's literal queue-overflow diagnosis. The second short interval
has 59.70 active-loop calls/sec, 10.61ms mean core wall, 9.93ms main-thread CPU,
one pause and re-priming. No intentional holds occur; audio failure prevents
the final video callback. This does not qualify sustained full rendering/sound.
Sampled playable minimum 134 frames is only 3.04ms, not the 64ms initial reserve.

Cached admission is reproduced in shipped source. 1.11 waits for a new worker
observation, reads post-HWSYNC state/pointers using preserved GET controls,
restores drain readiness and reports worker errors accurately. Independent
ARM and real-core consuming-native retry/snapshot/resume fixtures pass. Vendor
state transition and long-game audio/stability remain unproved. Nineteen prior
progress files/snapshots match; updated FF6 SRAM is archived. dmesg is absent,
and stock return follows a recorded B exit/cleanup, with no new poweroff
record. See [return](snes-mvp-1.10-return.md) and [repair](snes-mvp-1.11.md).

## 1.11 physical failure and 1.12 diagnostic boundary

The 1.11 return reaches playback and explicitly succeeds at one snapshot load,
then stops in post-fault SETUP. Two final reports contain 2,195/253 calls, with
no intentional holds and no full software queue. An earlier stderr fault and
both reports have a 384-frame pointer/count difference; its origin is unproved.
Current SRAM/snapshots match; the changed SRAM backup is archived. User confirms
audio error/our library. See [return](snes-mvp-1.11-return.md).

1.12 keeps the core/settings/controller and adds a bounded RAM transaction
history plus nonclearing kernel READ_ALL on fault, before audio cleanup. Its
wrapper persists fresh history and clears stale files. Software checks qualify
bounded capture; device kernel access and timing remain pending. This is not a
claimed stop/underrun fix, or proof of a hardware limit. See
[capture contract](snes-mvp-1.12.md).

## 1.12 return and 1.13 durable fault capture

The [1.12 return](snes-mvp-1.12-return.md) fails after 1,106 calls and one
successful snapshot load, with post-fault SETUP and the same 384-frame
pointer/count discrepancy. No intentional holds or full software queue occur.
The fresh final report survives; PCM history is absent, stderr empty and later
periodic/final diagnostic copies missing. Their exact loss mechanism and the
native stop cause remain unresolved; the backup report is historical 1.11.

[1.13](snes-mvp-1.13.md) writes fault history directly to the card and fsyncs
file and directory before returning the error. Capture errno/sync status/bytes
are explicit; failed temporary evidence survives cleanup. Actual client,
runner and immediate-exit wrapper fixtures pass, including injected sync
failure without changing PCM errno. Core/settings/admission remain unchanged.
Independent install readback retains all 22 private and 49 lab files and
stock/hook/core hashes. Physical capture, native continuity and full speed
remain pending; this is not a hardware-limit conclusion or a playback fix.

## 1.13 return changes the working failure model

[1.13](snes-mvp-1.13-return.md) preserves the fault history and kernel READ_ALL.
It fails after 26/230 calls; the second attempt loads/resumes a snapshot. The
retained phase produces about 37k accepted frames/sec against negotiated44.1k,
then application pointer diverges by three128-frame increments and SETUP.
Reserve erosion precedes that divergence: starvation is the leading trigger,
but the exact vendor response and audio contents during it remain unknown.
Display reservation is only1.066ms over230 calls. All20 private progress files
and stock/hook/core hashes match. Card unarmed, zero writes or new build.

The [execution-budget review](execution-budget-review.md) supersedes a sequence
of further small diagnostic retries: attribute the expensive phase, qualify a
whole-program A7 build and optimize the actual core/frontend work. More initial
silence or automatic restart cannot repair sustained underproduction. Existing
fixtures establish lifecycle/correctness, not the device's repeated slow phase.

## 1.16 sustained gameplay and1.17 diagnostic isolation

The [1.16 return](snes-mvp-1.16-return.md) records31,601 core calls/video
submissions over526.812 active seconds (59.985 calls/sec), zero holds/duplicates
and audio-write errors, one snapshot load and clean save/exit. User reports
combat/menu/playability substantially improved. All generated PCM is accounted
for; this is not panel scanout or effect-fidelity evidence. Two changed SRAM
files are archived;19 prior game-progress files and all original snapshots match.

The retained first70-call failure has roughly9ms main CPU but18–39ms wall
stalls, overlapping wrapper discovery/card copies at11.27–11.57s uptime. This
is a strong observer-workload hypothesis, not confirmed causality or the old
sustained18ms CPU deficit. [1.17](snes-mvp-1.17.md) removes routine diagnostics
from child lifetime, preserving durable faults and the exact1.16 core.
Installed/read back13:21 UTC, all26 private/49 lab files preserved and armed.

Both wind and blowing snow are reported missing in opening outdoor Narshe.
12,000 local frames match clean-core pixels/PCM/state; a private no-input capture
shows the outdoor mine entrance without visible blowing snow in inspected
frames. Baseline accuracy, expected effect/phase and audible wind remain
unresolved. No speculative weather/DSP change ships.

## 1.17 first launch and Magitek effect deficit;1.18 derived-color reuse

First FF6 attempt succeeded.35,763 calls average59.978/sec active, zero holds or
duplicates; snapshot load works. Terra Magitek Bio Blast (not Edgar Tools) leads
to audio error/our library. Final ordinary wall17.981ms/CPU16.638ms and sampled
inclusive PPU8.150ms identify transient effect cost; PCM production falls to
about40,066 frames/sec before reserve erosion and128-frame pointer steps.
Fresh native reports outrank stale1.16 wrapper run/backup logs. No new power-off
or core segfault established. Snow expectation was withdrawn by the user.

1.18 uses a bounded36KiB pre-math RGB tile cache with actual decode/CGRAM/
brightness/load invalidation. Complete Magitek replay equals clean output;
93.36% tile reuse and48.71% fewer lookup rows are work counts, not measured A7
speed. The earlier Lab1 cache lost; its result remains applicable evidence that
cache overhead/memory can exceed savings. [Details](snes-mvp-1.18.md),
[returned evidence](snes-mvp-1.17-return.md).

## 1.18 return: audio exit and FAT evidence loss

Magitek Bio Blast again returns to the library with a user-reported audio
descriptor error. Exact1.18 payloads verify; the candidate has not fixed that
failure. Two FAT backup entries are unreadable, and fresh fault/session files
plus current SRAM are zero bytes. A read-only check confirms invalid allocation
units and lost chains. Full readable card contents are privately hash-backed
up; snapshots and earlier SRAM survive. Repair/recovery consent is pending;
no card updates or re-arm. Stale1.16 stderr cannot price1.18 cache speed or the
latest stop. Filesystem damage is established; its cause and relationship to
audio remain unknown. [Return](snes-mvp-1.18-return.md).

Requested [Vesper boot art](vesper-boot.md) is qualified through original ARM
ZIP/sprite routines; stock code/handoff stays exact. Its guarded installation
waits for a healthy filesystem. No new core or audio policy ships from this
incomplete return.

## Physical boot return: Vesper unchanged — 2026-10-09

Ben saw unchanged solid boot and stock animation, then stock launcher. Returned
patched showlogo still has SHA ab56a67ae629e816a5752b1ad7cec2c335b46c82df84856f8a41376d2f919ebe.
FAT is healthy; strict archive snes-mvp-return-20261009T160157Z preserves51 MVP
and49 lab files. SD init does not launch showlogo. Actual early-boot owner is
unverified; offline sprite qualification did not establish executable ownership.
A passive consumed-once probe captures startup scripts, mountinfo and any active
showlogo executable privately. It never launches a splash, signals processes,
controls display or writes firmware. Offline capture fixture and archived device
BusyBox syntax checks pass. SNES/lab remain unarmed; audio remains unresolved.
On next return archive retro/vesper-boot-probe/results first, then restore exact
init.before-probe from the installation receipt. Physical acceptance has failed.

## Actual animation owner captured — 2026-10-09

Second physical test remains stock. Passive capture proves PID447 executes
`/showlogo` from internal root: captured198408-byte executable SHA
436d8018808b150c926274575a195f664e61db646f44713371019e9ae10caf3b
matches stock, not patched SD copy. Source-script capture failed because firmware
PATH lacks tr. Correct filename mapping uses shell case only; capture fixture
passes. Strict51-MVP/49-lab archive and all probe files preserved privately in
`device-evidence/snes-mvp-return-20261009T161740Z`; original init restored exactly
before corrected capture installation. No firmware mutation or audio changes.
Next capture must recover init.rc/init.project.rc and mountinfo to identify a
reversible startup seam. Internal solid-logo owner remains unproven.

## Captured boot route and SD-stage animation test — 2026-10-09

Corrected capture succeeds: init.project.rc launches /showlogo before sleep2,
mounts card /retro at /usr/retro, then launches SD init. Internal rootfs is RAM
rootfs; no firmware replacement is attempted. Captured stock owner and boot
scripts are archived privately in snes-mvp-return-20261009T162604Z. Diagnostic
init was restored exactly. New one-shot launch-vesper-boot.sh signals stock via
/tmp/vrtemu.log, waits for all non-zombie showlogo owners to exit, removes only
the RAM stop marker, launches qualified SD showlogo for3 seconds, signals it,
then waits/reaps its owned child before stock launcher. A release timeout refuses
replacement; an owned-child stall waits rather than starting a competing display.
Device BusyBox syntax and independent dummy-executable one-shot/reap/no-op checks
pass; physical display remains pending. Early solid firmware logo remains stock.
Installer checks healthy FAT, exact init/splash, archives progress and arms last.
No SNES/lab arming or audio change. This is a userspace animation handoff test,
not replacement of the earlier internal boot interval.

## Physical success is an added SD-stage animation — 2026-10-09

Ben observed: static D-R35, animated D-R35, then Vesper. Vesper is physically
accepted as an added SD-stage animation, not a replacement of either stock screen.
Returned startup log reports stock_released=1, owned child484 exit0 and reaped
before launcher. Strict51-MVP/49-lab archive plus complete animation files are
preserved in device-evidence/snes-mvp-return-20261009T163638Z. Marker consumed;
no rearming. The next boot follows stock. Audio remains unresolved.

Captured /init.project.rc starts internal /showlogo before sleep2 and SD init.
The internal executable matches the qualified stock ZIP owner. Replacing that
original animation requires an earlier boot hook or modifying the embedded root
filesystem image; SD init alone cannot change already displayed frames. Rootfs
is RAM-backed at runtime; editing its live copy would not establish persistence.
The static screen asset/owner remains unknown: bootloader or kernel is a hypothesis.
Prior investigation found no registered /proc/mtd partitions. No verified firmware
image/repack/flashing/recovery route is established. Do not flash or claim both
screens can be replaced yet. Next engineering scope is read-only firmware/boot
image inventory and recovery-method verification, not another SD display test.

## Persistent second-splash replacement requested — 2026-10-09

Ben explicitly authorizes discarding/replacing the original second animation.
Preserving its appearance is not a requirement. Current obstacle is persistent
boot-image access: kernel cmdline rootfstype=ramfs; internal init starts /showlogo
before SD init; no registered MTD partitions or verified flash updater/image or
recovery route established. Online D-R35 Plus card-restoration reports do not
establish internal firmware flashing for this unit. No raw-device or flash writes.
Original SD init restored after archived successful animation test. A passive
firmware-route probe inventories proc partitions/mtd/cmdline and device/tool
names, and captures sysinit/BusyBox privately for offline updater inspection.
Device BusyBox syntax passes. It does not open raw devices or touch displays.
Next return: archive probe results, restore exact init, inspect storage/update
owner before deciding whether persistent replacement is achievable.

## Firmware route return and USB dispatch correction — 2026-10-09

Complete passive capture archived privately in snes-mvp-return-20261009T165057Z
with strict51-MVP/49-lab progress preservation. Original init restored exactly;
no test armed. Only SD and RAM block devices; empty /proc/mtd and sys/class/mtd.
Vendor /bin/nand_part_info and /bin/nandsync exist; /dev/spidev0.0 exists but
its attached peripheral is unidentified. This does not establish flash access.

Offline exact sysinit disassembly: main at0x11540 dispatches only argument core;
other arguments, including usb_gadget, are ignored. sysInit at0x1151c initializes
PPU/DLA/audio/ADC only. Unreached usb_gadget_init at0x11260 loads usb-common only.
The script command /sysinit usb_gadget is therefore not evidence of active USB
gadget support; earlier suggestion overstated it. No button recovery sequence
found in this dispatch. This does not rule out boot-ROM/bootloader recovery.
Next work: inspect vendor NAND tools and identify SPI peripheral/boot storage
without raw writes; a persistent splash replacement remains unimplemented.

## Reusable passive device survey and test catalog — 2026-10-09

Build native Cortex-A7 inventory collector, exact firmware BusyBox one-shot
wrapper, guarded install/rearm/collect/restore commands, SHA-mapped analyzer and
private offline ELF review. Prioritize NAND helpers/module candidates, SPI/USB
identity and device tree; also capture platform/process/memory/power/input/audio
metadata and runtime/module inventories. Bound reads, bytes/jobs and scheduling;
explicitly retain errors, missing paths, truncation, caps and stale-run rejection.
16 independent native/ARM/timeout/sparse-shell/analyzer checks pass; physical
capture pending. Archive progress and restore exact init before repeats. No raw
hardware reads, vendor utility execution, flash writes or active lab rearming.
Catalog19 investigation questions and reuse existing active labs with their
ownership/contracts. NAND tools already preserved privately contain driver-load
and storage-operation code; inspect copies before invoking anything on-device.
[Suite coverage and next run](docs/device-survey.md).

## Survey1 storage failure and exact updater recovery - 2026-10-09

Survey1 returned329 of901 captures.521 missing nonempty captures occupy exactly
17,856 KB at32 KiB allocation granularity, matching521 recovered chains. All789
readable files survive approved repair; saves/runtime/lab hashes match baseline.
Old ROM deletion preceded the clean install check. Directory-growth/persistence
is plausible; exact media/driver/shutdown cause remains unproved. Survey2 uses
one indexed CRC32 bundle/report and a fresh-health restoration gate.21 software
checks pass; healthy-card rearm completed, physical return pending.

SPI0.0 DT node names NOR flash; UDC/gadget paths absent despite an enabled USB
controller declaration. Exact vrtemu main calls the Code.bkp updater; WQW/ZIP/CRC
checks precede flash programming. SPI_ROM.bin is a string, not a proven trigger.
No raw SPI transaction or recovery path qualified. See device-survey-1-return.md
and firmware-update-contract.md for evidence and next test.

## Survey2 intact return and SPI owner — 2026-10-09

All905 indexed captures verify on return:1,989 jobs,4,046,126 bytes, no failed or
truncated reads/caps, matching consumed run identity and wrapper exit0. Returned
FAT is clean;51 MVP/progress and49 lab files are preserved. Exact init was
restored after a fresh health check. This is one successful physical storage
return, not general media/driver/shutdown qualification.

The census finds stock vrtemu PID521, executable `/usr/retro/vrtemu`, FD8 owning
`/dev/spidev0.0`, character major153/minor0. The separately armed ID probe runs
synchronously before stock main, refuses another owner and sends only05/9f.
Eleven software checks pass; physical SPI identification remains pending. No
flash/configuration writes, full dump, recovery, original-splash replacement or
audio fix is qualified. See [return](device-survey-2-return.md) and
[probe](spi-identify.md).

## Physical SPI ID and pending full readback — 2026-10-09

Three physical responses are c84017c84017, with status00 before/after, five
successful messages, no competing owner or timeout and matching consumed marker.
SPI mode1024/eight bits/default20MHz is reported; single-lane at most1MHz succeeds
without global changes. Manufacturer/kernel references match the identifying
triplet C8 40 17 to GigaDevice64-Mbit NOR/nominal8MiB. Exact revision/package
and readable firmware layout remain unverified. FAT is clean and private progress
is preserved; exact init restored after fresh health check.

A separately armed two-pass reader keeps the working1MHz fields, uses fixed
03/24-bit/4KiB reads over the nominal range and compares both copies byte-for-byte.
Nine software checks and protected install/health readback pass. Physical full
readback is pending. No flash/configuration write, recovery, original splash
replacement or audio fix qualified. [ID return](spi-identify-return.md),
[readback procedure](spi-readback.md).

## Paired UART source capture - 2026-10-15

UART pair1 qualifies same-handler status/control/software queue/GIC correlation.
Sixteen exact-image guards, original handler retained,64 bounded tuples, explicit
query errors and restore/drain/unload.14 compiled groups include52 original-vs-
intercepted cases and all8 GIC combinations;18 owner/firmware-shell checks.
Diagnostic only: physical result and added A7 cost pending; no UART settings or
core/APU change. [Procedure and limits](uart-pair-probe.md).

## Paired UART installation - 2026-10-15

UART pair1 is armed once on I: from pushed source ec8ec39. Fresh7,813-file
archive,7,812 protected prior hashes, stock/ROM/progress and three clean FAT
checks pass. Four new payloads and sole marker/dispatcher verify. Physical
capture pending; boot once, wait for stock startup, power off and return card.
[Verified installation and procedure](uart-pair-probe.md).

## UART pair1 physical return - 2026-10-15

UART pair1 returned: all12,340 captured calls have both TX enables set and
GIC pending/active/unmasked.12,202 (98.88%) select neither service, including
1,324 with an empty software queue. Original FIFO-empty predicate ignores the
pending condition. Restore/unload and counter conservation pass; observer
strongly disturbs rate, so no CPU saving or causal correction claimed. Archive/
FAT/stock/ROM/progress verify; I: unarmed, no card writes or rearm.
[Paired evidence and next causal check](uart-pair-return.md).

## Wings2 firmware update qualification - 2026-10-15

Wings2 firmware update qualified:12 independent/original-ARM checks plus6 host
staging checks. Only the rootfs showlogo ZIP changes; accepted static screen,
other filesystem bytes, kernel and DT remain exact. Original updater RAM model
matches all8MiB after52 erases/13,312 pages. Authorized I: staging follows fresh
archive/FAT/hash/source checks; physical update still pending.
[Image contract and boot procedure](vesper-wings-firmware-update.md).

## Wings2 firmware staged - 2026-10-15

Wings2 firmware is staged on I: from pushed source e12c531. All8,455 prior
card files remain exact; fresh archive, clean FAT and independent full-package/
image readback pass. Only Code.bkp added; normal init unchanged, no UART test
armed. Physical flashing occurs on next normal boot and remains pending.
[Verified staging and boot instructions](vesper-wings-firmware-update.md).

## Wings2 flash return and UART next step - 2026-10-15

Wings2 flash user-reported successful. Return archive7,822 files; clean FAT,
stock/ROM/progress hashes verify. Exact completed Code.bkp removed; no other
host card changes and no IRQ test armed. Full post-update SPI readback remains
pending. Next UART correction must qualify the live FIFO-size/room contract:
probe initializes8 and TX sends half-size batches, then use a light original/
corrected/restored comparison. [Next test contract](uart-correction-plan.md).

## Reversible UART TX correction qualification - 2026-10-15

UART TX1 correction test qualified: guarded one-byte pending service with
TX_FULL/FIFO8 bounds, unchanged vendor RX/empty-FIFO paths and repeated exact
restoration.17 compiled groups include153 occupancy cases and100-byte draining
retry;21 owner/firmware-shell groups cover five phases and failure cleanup.
Physical result, silicon full-flag behavior and A7 saving pending. Separate
one-shot package; no firmware/core/APU change. [Test and boot procedure](uart-tx-correction-test.md).

## UART TX1 installation - 2026-10-15

UART TX1 is armed once on I: from pushed source a173f82. Fresh archive,
three clean FAT checks, all7,820 protected prior files/stock/ROM/progress and
four payloads/dispatcher/sole marker verify. Five5-second original/corrected/
restored phases, then unload/stock startup; physical FIFO/IRQ/CPU result pending.
[Installation and boot procedure](uart-tx-correction-test.md).

## UART TX1 physical causal return - 2026-10-15

UART TX1 physical causal test passes: original/restored6,951-7,060 IRQ19/sec,
corrected68.87/71.86, weighted98.994% reduction. Both restorations reproduce the
flood; TX counters/queues progress, RX/errors stay flat, no faults/bypass.
Restore/unload/exit0 and archive/FAT/stock/ROM/progress verify; I: unarmed.
CPU savings, wire/full-FIFO/mixed-RX and SNES benefit remain unmeasured.
[Physical result and limits](uart-tx-return.md).
