# EVD three-board split

The single `EnkelvoudServer` firmware is now split across two ESP32-S3 N16R8
boards. The Bluetooth source board is unchanged.

```
 (1) EnkelvoudSource ESP32          (2) EVDCDR                    (3) EVDCTR
     BT receiver                        PCM -> Opus                    everything networked
     I2S out  -------------->  I2S in (15/16/17)                        WiFi, UDP to nodes
     UART JSON ------------->  (control stays on CTR)  <--- UART --->   web dashboard, zones
                               pot on GPIO7                             DLNA, OTA, peers
                                                                        USB UAC, NVS
```

## What moved, and why

Opus and the volume pot were sharing a core with lwIP on the merged firmware:
a WiFi burst longer than a DMA ring lost audio permanently, and every network
stall showed up as encoder overruns. The split gives the encoder its own board.

| Concern | Before | Now |
|---|---|---|
| I2S capture (BT/AUX) | server | **EVDCDR** |
| Resampler / rate estimator | server | **EVDCDR** |
| Quiet mode, 10-band EQ | server | **EVDCDR** (PCM domain, must precede Opus) |
| Volume pot, master gain | server | **EVDCDR** |
| `opus_encode()` | server | **EVDCDR** |
| Encoder settings ownership + NVS | server | **EVDCTR** (pushed over the link) |
| Opus → UDP, zones, players, peers | server | **EVDCTR** |
| Dashboard, DLNA, OTA, USB UAC | server | **EVDCTR** |
| Volume pot pin | GPIO7 | **EVDCDR GPIO7** |

Two things follow the encoder and not the network: **quiet mode and the EQ**.
They are PCM-domain filters, so they cannot run after Opus encoding; keeping
them on the CTR would have meant decoding and re-encoding. The dashboard still
owns both (its sliders write the CTR, which pushes them down the link).

## Wiring

### EVDCDR

| GPIO | Direction | Function |
|---|---|---|
| 15 | in | I2S BCLK from the source board *(unchanged)* |
| 16 | in | I2S LRC from the source board *(unchanged)* |
| 17 | in | I2S DIN from the source board *(unchanged)* |
| 7  | in | volume pot, 3.3 V *(unchanged)* |
| 4  | in | link RX ← CTR GPIO17 |
| 5  | out | link TX → CTR GPIO16 |
| 6  | out | link READY (high while streaming) → CTR GPIO15 |
| 43/44 | — | USB serial console (flashing + logs) |

The BT pins are exactly where they were, so the source-board ribbon does not
move. The link takes GPIO4/5/6, which the merged firmware had declared as DAC
pins but never used (no I2S output was ever installed).

### EVDCTR

The harness is **pin-to-pin: CDR 4-4, 5-5, 6-6**. Roles are opposite on the
same numbers, because the CDR owns the other end of each signal:

| GPIO | Direction | Function |
|---|---|---|
| 4 | out | link TX -> CDR GPIO4 (its RX) |
| 5 | in | link RX <- CDR GPIO5 (its TX) |
| 6 | in | link READY <- CDR GPIO6 (beacon) |
| 9 / 10 | — | source-board UART (telemetry + CMD) |
| 19 / 20 | — | USB D- / D+ (UAC device) |
| 21 | in | factory reset |

GPIO7 (pot) and 15/16/17 (the old BT I2S + first link choice) are free here.
4/5/6 were the unused DAC declarations in the merged firmware.

Wires run straight across (4-4, 5-5, 6-6) plus a common ground; the crossing
happens in firmware, not in the harness. Keep the link wires short (< 30 cm)
at 3 Mbaud.

## Link

One full-duplex UART, **3,000,000 baud, 8N1**, framed:

```
A5 5A | ver(1) | type(1) | len(2) | seq(4) | payload(len) | crc16(2)
```

| Type | Direction | Payload |
|---|---|---|
| `0x01` AUDIO | CDR → CTR | `captured_ms(4)` + Opus bytes (≤ 1 kB per 20 ms) |
| `0x02` STATUS | CDR → CTR | JSON telemetry, 1 Hz |
| `0x03` CTRL | CTR → CDR | JSON settings, on change + 1 Hz |
| `0x04` PCM | CTR → CDR | `captured_ms(4)` + int16 stereo (DLNA / USB only) |
| `0x05` HELLO | both | reserved |

CRC-16/CCITT-FALSE over `ver..payload`. A producer never touches the UART: it
enqueues a 6-deep TX frame queue, one task owns the port, one task owns the
parser. Queue-full drops the newest frame (the audio-path policy).

`CTRL` carries `mv, cx, br, vb, vc, sg, ap, sr, qm, qe, g[10]` — volume,
complexity, bitrate, VBR, VBR constraint, signal, application, sample rate,
quiet, EQ enable and the ten EQ gains (dB × 10). Unknown keys are ignored, so
either board can be flashed alone.

`STATUS` carries `sr, inHz, us, drop, pot, mv, cx, br, vb, vc, qm, qe, frames,
up` so the CTR dashboard reports what the CDR is actually running, not what it
was last told.

## Core map

**EVDCDR** (no WiFi at all):

| Core | Task | pri |
|---|---|---|
| 1 | `audioRead` (I2S DMA) | 6 |
| 1 | `audioEncode` (`opus_encode`) | 5 |
| 1 | `linkTx` (UART) | 6 |
| 1 | `linkRx` (UART parser) | 5 |
| 0 | `audioProc` (resample/EQ/quiet/volume) | 2 |
| 0/1 | `loop()` — pot, 1 Hz status | 1 |

**EVDCTR** (requested policy: only WiFi on core 0):

| Core | Task | pri |
|---|---|---|
| 0 | WiFi / lwIP | system |
| 0 | `AsyncTCP` (HTTP dashboard, OTA) | 1 |
| 0 | `udpSend` (audio pacer) | 3 |
| 0 | `clockSync` (UDP) | 3 |
| 1 | `linkRx` — Opus frames → `opusQueue` | 5 |
| 1 | `linkTx` — UART writes | 4 |
| 1 | `linkPcm` — DLNA/USB PCM → CDR | 4 |
| 1 | `usbFeed` — UAC capture → PCM | 5 |
| 1 | `linkCfg` — settings push | 3 |
| 1 | `linkStat` — CDR watchdog | 2 |
| 1 | `loop()` | 1 |

## Source selection

The source board's UART (track metadata, `CMD:` transport, OTA to the source)
stays on the CTR, so the dashboard keeps working. Audio from BT/AUX arrives at
the CDR over I2S. USB UAC stays on the CTR (its port is there) and is forwarded
to the CDR as PCM, as is DLNA.

## Failure modes to know

| Symptom | Meaning |
|---|---|
| `/api/state` shows `cdrOnline:false` | no STATUS frame for 3 s: check link wiring, baud, and CDR power |
| Audio silent, `cdrOnline:true` | CDR has no I2S clock (source off) or the source is paused |
| Crackle with `crcErrors` climbing | link wire too long / bad ground at 3 Mbaud |
| Dashboard changes never take | `g_linkCfgDirty` not set by that handler, or the CTRL frame is being dropped |

## Diagnostics: what a recording now covers

Before the split, an Analyze recording could describe the LAN, the nodes and
the source board — but had no way to see the second ESP32. The CTR now exposes
a `cdrLink` object on both `/api/state` and `/api/stats`, and the generated
report gains a **`=== CDR Encoder Board / Link ===`** section:

- link state, and the share of the recording the CDR was online for
- Opus rate, measured input rate, complexity/bitrate/VBR, quiet/EQ, pot + volume
- encode time (avg / min / max) reported by the coder board
- absolute counters **and their delta across the recording window**: CRC errors,
  resyncs, TX drops, encoder drops
- CDR uptime, with any reboot detected during the window
- a one-line verdict, and the first 10 moments an error counter moved

That makes the three failure domains separable in a single report: node/network
(latency, rebuffers), source board (UART/BT), and CDR/link (CRC, reboot,
encode time). The CTR's own log lines (`CDR online`, `CDR silent for 3 s`) still
appear in the Log Lines section.

## Serial diagnostics (EVDCDR)

The coder board has no web UI, so its console is the only view it has. At log
level 3 it prints:

- **boot banner** — firmware, pin map (BT BCLK/LRC/DIN, pot, link RX/TX/READY),
  ADC mode, I2S mode, encoder parameters, heap/PSRAM/cores
- **`[POT]`** on every ≥2 % change — raw counts, millivolts, position %, volume %
- **`[CTRL]`** when a settings frame from the CTR actually changes something
- **`[STAT]` every 5 s** — input rate vs Opus rate, bitrate, complexity, frames,
  drops, encode µs avg/peak/overruns, queue depths, link TX/RX/CRC/resync,
  pot raw+mV+pos, master volume, quiet/EQ, free heap

`POT_ADC_INVERT` (top of `EVDCDR.ino`) flips the pot curve for a
reverse-wired pot; the raw counts in the log tell you which way it is wired.

## Build / flash

Both are plain Arduino sketches (no PlatformIO project file). The folder name
matches the `.ino`, so `arduino-cli compile` works from the parent:

```
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi EVDCDR
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi EVDCTR
```

`partitions.csv` in each folder is the 2 × 4 MB OTA layout. The **dashboard
source of truth is still `EVDCTR/EVDCTRL.h`**; regenerate `EVDCTR/EVDCTRL_GZ.h`
with `gen_gz.py` after editing it.


## Link UART

The link drives the IDF UART driver directly (`uart_driver_install` +
`uart_param_config` + `uart_set_pin` + `uart_read_bytes` / `uart_write_bytes`),
not Arduino's `HardwareSerial`.

That is not stylistic. `HardwareSerial::begin(baud, fmt, rx, tx)` only applies
the pin mux on the **first** open of a port; any later `begin()` re-applies the
baud and framing but leaves the UART talking to the previous pads. The symptom
was indistinguishable from a wiring fault: the UART passed an internal echo
test, a GPIO pin-finder confirmed the jumper between the right pads, and the
link still received nothing but noise. `uart_set_pin()` is explicit and
idempotent, which is what a port that can be re-opened needs.

Do not reintroduce `HardwareSerial` here.


## OTA

| Board | Path | Notes |
|---|---|---|
| CTR | browser upload -> LittleFS spool -> apply | self, players, source |
| Source | CTR streams over the source UART (`OTA_BEGIN`/`DATA`/`END`) | pre-existing |
| CDR | CTR streams `cdr_*.bin` over the inter-board link | `POST /api/ota/cdr/apply`, `GET /api/ota/cdr/status` |

The coder-board path is **parked**: BEGIN and the partition erase work, but the
DATA phase stalls (flash writes fall behind the wire and the writer never
reports progress). USB flashing remains the supported way to update EVDCDR.

## Link baud

2 Mbaud, not 3. At 3 Mbaud the CDR->CTR wire showed ~2.5 corrupted frames/s
(5 %) while CTR->CDR was clean - a harness problem, not framing. 2 Mbaud cuts
that by ~30 % and still carries 250 KB/s, which covers 48 kHz stereo PCM
forwarding (~205 KB/s with framing) as well as the Opus stream (~25 KB/s).
If the PCM path is ever used at full rate, check the margin.
