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

## 1. Coder-board OTA over the link — PARTIALLY WORKING (~85 %)

- **Files:** `EVDCDR/EVDFwUpd.h`, `EVDCTR/EVDOTA.h` (`otaPushToCdr`), `EVDCTR/EVDRoutes.h`.
- **Now:** BEGIN works, the partition erase completes, the transfer proceeds at
  ~7 KB/s (flash-erase bound) and reaches ~85 % before failing. The running
  image is never damaged — `Update.end()` only runs on a complete, CRC-correct
  image, so a failed transfer leaves the old firmware bootable.
- **Fixed in this pass (keep these):**
  - TX queue depth 6 -> 16: the 6-deep queue stayed full of the 3x audio
    copies, so OTA ACKs were silently dropped and the sender waited out its
    full timeout for an ack that never left.
  - `cdrFwSendAck()` now blocks until the ack is queued (was fire-and-forget).
  - The coder board also ACKs as soon as its write queue drains, not only every
    8 chunks — that removed the "sender waiting for 4500, receiver holding 4500
    but silent until 8000" deadlock.
  - The sender continuously rewinds to the receiver's accepted offset instead
    of waiting for the window timeout.
  - Audio sending is skipped while a transfer is open (firmware takes priority).
- **Last failure seen:** either "short read from spool" at ~85 % (the LittleFS
  read returns 0 while `off < size`; the seek diagnostics did not print) or
  "coder board stopped acknowledging". A reopen-on-resync attempt caused a
  transport-board reboot and was reverted.
- **Next steps:**
  1. Log `f.position()` / `f.size()` on the failing read (the LOGE is in place;
     it did not fire, which suggests the failure is on the ack path, not the
     file).
  2. Try 4 KB chunks: the transfer is bound by one 4 KB sector erase (~500 ms),
     so batching may not help, but it halves the frame count.
  3. Consider `esp_ota_write` directly instead of the Arduino `Update` layer.
- **Until then:** USB flashing remains the supported way to update EVDCDR.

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

## 8. Source-board UART has no recovery path

- **File:** `EVDCTR/EVDMain.h` (the 5 s `GET_BT_DEVICES` poll).
- An auto-swap of TX/RX was removed because it flipped during idle periods and
  broke a working link. A reversed pair now simply stays silent.
- If wanted: re-add a swap that only flips while polling is active and locks on
  the first byte received.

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
