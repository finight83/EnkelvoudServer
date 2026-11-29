# To be done

Working notes for the split two-board server. Everything below is a known
defect, a parked feature, or a deliberate workaround that should be revisited.
Ordered roughly by impact.

## 1. Coder-board OTA over the link — PARKED, DATA phase stalls

- **Files:** `EVDCDR/EVDFwUpd.h` (receiver + writer task), `EVDCTR/EVDOTA.h`
  (`otaPushToCdr`, `otaCdrJobTask`), `EVDCTR/EVDRoutes.h` (`/api/ota/cdr/*`).
- **State:** BEGIN is accepted and the OTA partition erase completes; the first
  few KB of DATA are written, then no further ACK progress and the sender gives
  up with "coder board stopped acknowledging". The running image is never
  damaged (CRC + `Update.end()` guard).
- **Fixed so far:** sub-type off-by-one in the DATA parser, expected-vs-written
  offset handling, queue backpressure, `Update.abort()` before `begin()`.
- **Next steps to try:**
  1. Log the writer task's per-chunk progress to see whether it is blocked in
     `Update.write()` or never scheduled.
  2. Write 4 KB chunks instead of 500 B (the Arduino `Update` layer erases a
     4 KB sector per page).
  3. Bypass the `Update` class and call `esp_ota_begin` / `esp_ota_write`
     directly.
  4. Pause the audio pipeline (`otaPauseAudio`) during the transfer.
- **Until then:** USB flashing is the supported way to update EVDCDR. The
  dashboard button exists and reports the failure honestly.

## 2. Link loses ~12-14 % of CDR->CTR frames (hardware, masked in firmware)

- **Symptom:** `crcErrors` on the CTR rises ~2-7/s while the reverse direction
  has had 6 errors in ~35 minutes.
- **Cause:** one wire — CDR GPIO5 (TX) -> CTR GPIO5 (RX). Re-seat/replace it and
  run a ground return alongside it.
- **Workaround in place:** `cdrSendAudio()` sends each audio frame **three
  times** and `ctrLinkRx()` drops duplicates by capture timestamp. That took the
  player from 43.2 to 49.7 packets/s and gaps >20 ms from 5/s to 0.4/s.
- **TODO once the wire is fixed:** drop back to one copy. Make the count a
  `#define` (`EVD_AUDIO_COPIES`) instead of three literal calls.

## 3. Lost audio frames are invisible to the players

- **Files:** `EVDCTR/EVDLinkCtr.h` (`pkt.seq = g_ctrAudioSeq++`).
- The UDP sequence number is assigned when the CTR **queues** a frame, so a
  frame destroyed on the wire consumes no seq and the player sees a gap-free
  stream. It reports 0 missing / 0 concealed while silently skipping 20 ms.
- **Fix:** carry the CDR's own frame counter through the link and use it as the
  UDP sequence number. Then a real loss becomes a real gap, the player conceals
  it properly, and health counters stop lying.

## 4. `/api/ota/plan` lists only 3 of the 5 players

- **File:** `EVDCTR/EVDOTA.h` (`otaProbeNodes`).
- Two nodes (`.215`, `.216`, zone "Rear"/"Sub") never appear in the plan even
  though they stream and answer `/api/health`. The OTA wizard therefore cannot
  update them.

## 5. `/api/audio/encoding` reports `"saved": false` while settings persist

- **File:** `EVDCTR/EVDPlayers.h` (`handlePostAudioEncoding`).
- A reboot test proved complexity/bitrate survive, so the flag is misleading.
  Either set it from the actual NVS result or rename it to `needsReboot`.

## 6. Boot-time pin-finder is dangerous

- **File:** `EVDCTR/EVDLinkCtr.h` (`ctrPinFinder`, gated by `LINK_AUTODETECT`).
- It drives every candidate pad as a GPIO output at boot. It once left the
  source UART unable to receive. Keep it disabled, or make it run only on an
  explicit request from the dashboard.

## 7. Dead / misleading code

- `EVD_LINK_T_HELLO` (`EVDLink.h`) is defined but never sent — implement a
  handshake or delete it.
- `g_linkSelfTestOk` is set to `true` unconditionally and exposed as
  `uartSelfTest`; it is not a test result. Remove it or run a real one.
- `EVDCTR/build_opt.h` and `EVDCDR/build_opt.h` must stay comment-free; the
  compiler treats `//` lines as linker input.

## 8. Source-board UART has no recovery path

- **File:** `EVDCTR/EVDMain.h` (the 5 s `GET_BT_DEVICES` poll).
- An auto-swap of TX/RX was removed because it flipped during idle periods and
  broke a working link. If a user plugs the pair backwards there is now no
  automatic recovery — only silence (`uartLines` stays 0).
- If wanted: re-add a swap that only flips while polling is active and locks on
  the first byte received.

## 9. USB moved to the coder board — no failure surface

- The CTR no longer opens GPIO19/20 (`-DEVD_HAS_USB_DEVICE_LIB=0`); the CDR owns
  the UAC device. The CTR still reports `activeSource = USB`, so if the host is
  not plugged into the **CDR's** OTG port the result is silence with no
  diagnostic.
- **TODO:** expose the CDR's UAC state in its STATUS frame and show
  "USB not connected" in the dashboard's Source panel.

## 10. Encoder stack placement is a switch, not a decision

- `EVDCDR/EVDCDR.ino` `CDR_ENC_STACK_PSRAM`, default `0` (internal DRAM).
- Measured at 48 kHz stereo / 192 kbps / complexity 4:
  internal **8.1 ms** per frame (core 1 ~41 %), PSRAM 64 KB **9.5 ms** (~48 %),
  both stable. PSRAM is viable with enough size — the original crashes were an
  undersized stack, not PSRAM itself.

## 11. Playout headroom is thin with triple-send

- Players sit at 9-49 ms of headroom with a 190 ms target. The triple copies
  arrive in bursts. Consider raising the default buffer to ~250 ms.

## Housekeeping

- The firmware currently exists twice: `E:\Enkelvoud\EVDCDR` + `EVDCTR` (the
  working copies) and the same folders inside this repository. Pick one as
  canonical; the repo needs them inside itself to be pushed to GitHub.
- `.gitignore` covers `build/`, `__pycache__/`, `*.pyc`, `_extracted.html` and
  Windows editor `.tmpdir` leftovers.
