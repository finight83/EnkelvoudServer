# To be done

Working notes for the split two-board server. Ordered roughly by impact.
Last updated: 2026-11-30.

---

## *** TEST WHEN HOME ***

These changes were made without audio available, so they are **unverified by
ear** and must be checked before trusting them:

1. **Audio quality overall.** The player counters say the stream is clean
   (50.0 pkt/s, concealment only on a genuine loss), but nobody has listened
   since the frame-index/UDP-seq change and the triple-send workaround.
2. **CPU vs complexity — the "suspiciously low" number.** Measured with the
   source connected but playing **silence**: the Opus payload was ~4 bytes per
   frame (24 B on the wire including both headers and the 3 copies), and encode
   stayed flat at 4.7-5.8 ms for complexity 0/4/7/10. The metric is consistent
   with that (5 ms per 20 ms frame = 25 % of one core, reported c1 = 26 %).
   **Play real music and re-measure**: at complexity 10 expect ~15-20 ms per
   frame and core 1 near 75-100 %. If it stays at 25 % with music playing, the
   complexity is not reaching `opus_encoder_ctl()` and that needs fixing.
3. **PSRAM in use.** The coder board now allocates its OTA chunk queue (16 KB)
   from PSRAM (`EVDFwUpd.h`, `[psram-fw-queue]`). Verify:
   - normal playback is unaffected (audio never touches that queue),
   - a coder-board OTA still reaches ~85 %+ and does not corrupt anything,
   - the new `CDR PSRAM %` pill reads ~1 % and `PSRAM %` on the transport ~0 %.
4. **Triple audio send.** It is masking the faulty CDR->CTR wire. Once that wire
   is replaced, cut the copies back to one and confirm the player still shows
   50 pkt/s with no concealment.

## 1. ~~Coder-board OTA over the link~~ - WORKS

Full image (1,277,376 B) streamed to the coder board, CRC-checked, rebooted, link
back up, player at 50.2 pkt/s. ~3 minutes, ~7 KB/s (flash-erase bound).

Three separate bugs had to go, in this order:

1. **ACK starvation** - the 6-deep link TX queue was permanently full of the
   three audio copies, so `cdrFwSendAck()` (fire-and-forget) silently dropped
   acks and the sender waited out its full timeout. Fixed with `EVD_LINK_TXQ_DEPTH
   16`, a blocking ack, and an ack as soon as the write queue drains.
2. **Spool read/send desync** (the real "short read from spool") - a failed
   `evdLinkSend` still consumed 500 B from the file, so every retry advertised
   the wrong offset and the position ran ahead of `off` (observed: off
   1,276,376 / pos 1,277,376). Fixed by seeking back to `off` before retrying.
3. **Single-frame control loss** - BEGIN/END are single frames; one queue-full
   at the finish killed an otherwise perfect transfer. Both now go through
   `otaSendControl()` which retries for up to ~1 s.

Also still in place: audio is suppressed while a transfer is open, and the
sender continuously rewinds to the receiver's accepted offset.

## 2. ~~Link loses frames (hardware)~~ - RESOLVED by the soldered harness

- The faulty jumper is gone: the boards now use the **J3 harness** (rows 4/5/6
  = GPIO1/2/42, row 22 = GND) with 3 mm solder bridges. Measured on the new
  harness: **0.04 % CRC per frame** (was ~14 %), and the player receives a full
  50.0 pkt/s.
- The triple send is gone. `EVD_AUDIO_COPIES` in `EVDCDR.ino` now defaults to
  **1**; raise it only if a genuinely bad wire comes back. Link load dropped
  from ~151 frames/s to ~50.
- Remaining player-side misses (~0.16 % = 1 concealed frame per ~13 s on a WiFi
  player) are above the link's own 0.04 % CRC, so they are the WiFi hop to the
  player, not the link. Set `EVD_AUDIO_COPIES 2` if that ever becomes audible.

## 3. ~~Lost audio frames were invisible to the players~~ — DONE

- The coder board now sends its own frame index in the audio payload
  (`captured_ms(4) + index(4) + Opus`) and the CTR uses that as the UDP
  sequence number, so a genuinely lost frame is a real gap the player conceals
  instead of a silently shortened timeline.
- Verified: 50.0 packets/s, and a rare loss now shows as `miss +1 / conc +1`.

## 4. ~~/api/ota/plan lists only 3 of 5 players~~ — NOT A BUG

- Re-checked with all nodes awake: the plan lists all five. The earlier
  3-of-5 was transient reachability while nodes were rebooting.

## 5. ~~`saved:false` in the encoding response~~ — DONE

- Response is now `{"ok":true,"applied":true,"persisted":<save>}`, so a live
  slider update no longer looks like a failed save.

## 6. ~~Boot-time pin-finder~~ — REMOVED

- `ctrPinFinder()` is gone; it drove every candidate pad at boot and once left
  the source UART unable to receive.

## 7. ~~Dead / misleading code~~ — DONE

- `EVD_LINK_T_HELLO` removed (unused), `g_linkSelfTestOk` removed (it was set to
  true unconditionally and reported as a test result).

## 8. ~~Source-board UART recovery~~ - DONE

- `watchdogReceiverLink()` (EVDPlayers.h, called from loop()): if the upstream
  module has been silent for 20 s **while the server is still polling it**, the
  UART is torn down and re-installed (`uart_driver_delete` + `begin`), at most
  once per 30 s. Verified: log shows `src-uart: silent 20s, re-installing UART2
  (RX=9 TX=10)` and the link came back with heartbeat age 114 ms.
- The watchdog is gated on the same 15 s `/api/source/info` activity window as
  the `GET_BT_DEVICES` poll, so an idle dashboard does not cause endless
  re-installs of an idle link.
- Why it wedges in the first place is still unknown; the watchdog converts it
  from "dead until reboot" into a 20 s blip.

## 9. ~~USB failure surface~~ — DONE (API) / dashboard still open

- The coder board reports `usb` in its STATUS frame (UAC speaker running), the
  CTR mirrors it as `cdrLink.usbReady`, and `/api/state` shows it.
- **Still to do:** the dashboard's Source panel should show "USB not connected"
  when `activeSource = USB` and `cdrLink.usbReady` is false.

## 10. Encoder stack placement is a switch, not a decision

- `EVDCDR/EVDCDR.ino` `CDR_ENC_STACK_PSRAM`, default `0` (internal DRAM).
- Measured (48 kHz stereo, 192 kbps, complexity 4): internal **8.1 ms**/frame
  (core 1 ~41 %), PSRAM 64 KB **9.5 ms** (~48 %), both stable. PSRAM is viable
  with enough size — the original crashes were an undersized stack.

## 11. Playout headroom — re-evaluate

- With the frame-index sequence numbers and triple send, players show ~0.03
  gaps/s and 30-70 ms of headroom at a 190 ms target. Probably fine now; raise
  the default to ~250 ms only if dropouts persist after the wire is fixed.

## Housekeeping

- Firmware lives only in `EnkelvoudServer/EVDCDR` and `EVDCTR` (the duplicates
  at `E:\Enkelvoud` were removed after a byte-for-byte comparison; a safety zip
  is in `_checkpoints/`).
- `.gitignore` covers `build/`, `__pycache__/`, `*.pyc`, `_extracted.html` and
  Windows editor `*.tmpdir` leftovers.
- `build_opt.h` must stay comment-free on both boards.

## 12. Recorder: missed ticks are now reported

`startRecording()` keeps a `missedTicks` counter and the report prints
`Missed: N tick(s)` when a fetch set overran the 1 s cadence (busy server, OTA
in flight, throttled tab). The widened "Interval" line was being read as a
sampling bug; it is a gap, not a stretch.

## 13. Report copy: no more hardcoded baud

The link verdict said "check ground and wire length at **3 Mbaud**" while the
link runs at 2. Now baud-agnostic. The `CDR offline` pill and the EVDSPLIT
wiring section were updated from the old 4-4/5-5/6-6 harness to the current
J3 rows 4/5/6 (GPIO1/2/42) + GND.

## 14. *** LOOK AT THE GROUND *** (user reminder, 2026-12-02)

Both the link noise and the wedging source UART point at the same thing: the
ground return between the boards.

- Link stray bytes: **159/s** during a bad window (was ~34/s when the harness
  was first soldered). CRC bursts arrive in clumps: 23 corrupted frames in 60 s,
  then 0 for minutes.
- The source board's control UART wedges and is rescued by the watchdog
  (`src-uart: silent 49s, re-installing UART2`) roughly every 10 minutes.
- The I2S BCLK from the source board runs at 1.41 MHz on a 5 cm wire. If its
  return current shares the link's ground path, that is the injection.

To do: run a dedicated ground from the source board straight to the coder
board (star point, not shared with the link run), twist the I2S wires with
their own ground, and re-measure `strayBytes`.

## 15. Delayed audio duplicate - IMPLEMENTED (de-dupe window widened first)

Order that works:

1. `ctrAudioIdxDuplicate()` (EVDLinkCtr.h) keeps the last **8** frame indices
   instead of only the last one. A late copy of a frame already forwarded is
   dropped; a late copy whose original was lost still gets through.
2. `[audio-copy-delayed]` (EVDCDR.ino) sends one copy immediately and a second
   **2 frames (40 ms)** later from a 4-slot ring. A burst now has to span 40 ms
   to take both copies.
3. `EVD_AUDIO_COPIES` is back to 1 (the delayed copy is the second one).

Measured over 5 min: 15,002 packets at **50.0/s**, 1 concealed, **16 discarded**
(the earlier attempt without the window produced 813 concealed and 15,819
discarded in the same period), crc +0, 30,269 link frames (2 x 50/s).

Still to prove: that it survives a real burst - the 5-minute window that
validated the plumbing happened to have zero CRC errors.

## 16. TV over Bluetooth: "super soft" - DONE (2026-12-05)

**Symptom.** A TV connected over A2DP played, but very quietly. A PC and a
phone were fine.

**Cause.** A TV never sends AVRCP volume. On connect the source forces
13/127 (10 %) for every peer, and the 3 s fallback used to raise that to full
scale for non-computer peers - but [connect-volume-10] made it *hold* 10 % for
everyone. With the attenuation on our side of the link, the TV's own volume
slider could do nothing about it.

**Fix** (EnkelvoudSource, EVDBTMain.h `serviceVolumeFallback`): a COMPUTER peer
still holds 10 % (its volume arrives separately from the Windows mixer, and
unity would blast the room on connect); every OTHER peer now goes to 127 once
no AVRCP volume arrives in 3 s, so the TV attenuates and the room is not
"super soft". Verified live: `vol=127` four seconds after the reconnect.

**Also in the same session** (the TV exposed two more):

1. **[opus-backlog-cap]** The transport board held a standing 12-frame queue
   (240 ms): bursty arrivals, paced departures, matching averages, so it never
   drained. Every node ran ~100 ms late with an empty queue. Dropping the
   OLDEST frame above 3 bounds the delay; measured after: opusQD 0, avgLat
   243 ms -> 0.6 ms, headroom -100 ms -> +27 ms, 50 pkt/s, 0 late.
2. **[cdr-output-pacer]** The coder forwarded each frame the moment it was
   encoded, so a burst of I2S chunks became a burst on the link. With a
   44.1 kHz source the resampler smoothed it; a 48 kHz TV in passthrough did
   not. It now waits out the remainder of the frame period before sending, so
   the wire sees one frame per 20 ms regardless of chunk arrival.

### Note 16b - the cap was too tight (2026-12-06)

`EVD_OPUS_MAX_BACKLOG` 3 was clipping the peak of every burst: the coder sends
two copies per frame (one immediate, one 40 ms later), so arrivals come in pairs
and the 3-frame ceiling dropped ~9 frames a minute - each one a 20 ms hole,
heard as a regular glitch. Raised to 6, which still bounds the standing delay at
120 ms (well inside the 300 ms buffer).

Measured over 90 s after the flash: drops +0 (was ~9/min), late 0, concealed 0,
queues 7-8 frames, headroom 8-48 ms.

Also tried and reverted: a blocking output pacer on the coder. It did not change
the encode cost (enc stayed ~12 ms) and it delayed the encode task, so it was
removed. The encode cost comes from complexity 6 + EQ + VBR at full scale, and
it is present at 44.1 kHz too - not TV-specific.

## 17. Crossovers are per-driver and deliberately adjustable (2026-12-06)

Not a fixed complementary crossover, and must not be "fixed" into one.

Each node drives up to 4 drivers and each driver has its own HP/LP pair on two
sliders, so the operator matches the bands to the drivers that are actually
installed - e.g. sub 0-90, woofer 80-200, mid 150-10000, tweeter 5000-20000.
Overlap is intentional (it fills the region between two real drivers), and so is
a gap. The per-driver volume is the trim for the +6 dB where two bands overlap.

An audit on 2026-12-06 flagged the overlap as a flaw and proposed forcing both
sides of each crossover to one frequency. That was wrong: it would remove the
only mechanism for following real hardware. The intent is now recorded at the
top of EVDPFilters.h so the same mistake is not made again.

Still valid from that audit (correctness, no sound change):
- a filter silently bypassed by the 20 Hz / 0.44*fs gate,
- low > high is only rejected by /save, not by SpeakerFilter::configure(),
- the idempotency key ignores fs, so a rate change would keep stale coefficients,
- the subsonic 15 Hz state-preservation trick assumes those coefficients never
  change (document/assert it if the cutoff ever becomes a setting).
