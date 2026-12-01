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

Current build: the **J3 harness on rows 7/8/9** (`..._HARNESS_J3 2`) -
GPIO41/40/39, the trio furthest from the antenna end. Measured A/B over 180 s
each: rows 4/5/6 gave crc +37 / resync +29,477; rows 7/8/9 gave crc +38 /
resync +14,678. Same corruption rate, **half the stray-byte noise**, so rows
7/8/9 is the keeper. Rows 4/5/6 is `..._HARNESS_J3 1`.
The bench/loose-jumper build uses J1 4/5/6 instead (`..._HARNESS_J3 0`); the
pin numbers below are the J3 set. Roles are opposite on the same numbers,
because the CDR owns the other end of each signal:

| GPIO | Direction | Function |
|---|---|---|
| 1 | in | link RX <- CDR GPIO1 (its TX) |
| 2 | out | link TX -> CDR GPIO2 (its RX) |
| 42 | in | link READY <- CDR GPIO42 (beacon) |
| 9 / 10 | — | source-board UART (telemetry + CMD) |
| 19 / 20 | — | USB D- / D+ (UAC device) |
| 21 | in | factory reset |

GPIO7 (pot) and 15/16/17 (the old BT I2S + first link choice) are free here.
4/5/6 were the unused DAC declarations in the merged firmware.

Wires run straight across (1-1, 2-2, 42-42) plus a common ground on row 22;
the crossing happens in firmware, not in the harness. J3 carries no power
pins, so a stray bridge cannot reach 5 V. Keep the link wires short.

## Link

One full-duplex UART, **2,000,000 baud, 8N1**, framed:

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
| Crackle with `crcErrors` climbing | link wire too long / bad ground return |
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

## Physical harness: which holes to join

Both boards are ESP32-S3-DevKitC-1 (44-pin, 2x22): **J1** is the left column and
**J3** the right column, front view, pin 1 at the **antenna** end.

| Row | J1 (left edge) | J3 (right edge) |
|----:|---|---|
| 1 | 3V3 | GND |
| 2 | 3V3 | TX (U0TXD / 43) |
| 3 | RST | RX (U0RXD / 44) |
| 4 | 4 | 1 |
| 5 | 5 | 2 |
| 6 | 6 | 42 |
| 7 | 7 | 41 |
| 8 | 15 | 40 |
| 9 | 16 | 39 |
| 10 | 17 | 38 |
| 11 | 18 | 37 (PSRAM) |
| 12 | 8 | 36 (PSRAM) |
| 13 | 3 | 35 (PSRAM) |
| 14 | 46 | 0 (BOOT) |
| 15 | 9 | 45 |
| 16 | 10 | 48 |
| 17 | 11 | 47 |
| 18 | 12 | 21 |
| 19 | 13 | 20 (USB D+) |
| 20 | 14 | 19 (USB D-) |
| 21 | 5V0 | GND |
| 22 | GND | GND |

Because GPIO4/5/6 are on J1 on *both* boards, two identical boards lying face up
present J3 against J1 and the same-numbered holes do not line up. Two ways out:

### Recommended: J3 against J3 (coder face up on the left, transport flipped)

- Coder board: **face up, on the left**. Its J1 edge (I2S in, volume pot, and
  anything else audio-side) faces outward - the open side.
- Transport board: **turned over left-right, on the right** (antenna end stays
  at the same end as the coder board). Its J3 edge then faces the coder's J3.
- Rows line up one for one; both boards use their own J3 pins:

| Row | Coder (left) J3 | Transport (right) J3 | Signal |
|----:|---|---|---|
| 4 | GPIO1 (TX) | GPIO1 (RX) | audio/status CDR -> CTR |
| 5 | GPIO2 (RX) | GPIO2 (TX) | control CTR -> CDR |
| 6 | GPIO42 (READY) | GPIO42 (READY) | beacon |
| 22 | GND | GND | ground |

- **J3 carries no power pins**, only GND, so a stray bridge cannot reach 5V
  (J1 has 5V0 directly above its GND at rows 21/22 - the reason to avoid a J1
  harness).
- Rows 4/5/6 are the 4th, 5th and 6th holes below the top edge; row 22 is the
  bottom hole.
- Enable `EVD_CDR_HARNESS_J3` in `EVDCDR.ino` and `EVD_CTR_HARNESS_J3` in
  `EVDCTR.ino` (both default to 0 = the loose-jumper bench build).
- The coder board's USB sockets stay on top and reachable; the transport board's
  USB points down, so give it ~5 mm clearance.

### Alternative: J1 against J1 (flip the coder board, keep 4/5/6)

Put the coder board component-side down on the left and the transport board face
up on the right. Rows match one for one with GPIO4/5/6 and row 22 = GND, and no
firmware changes are needed - but the coder board's whole audio edge (I2S in, pot)
ends up sandwiched between the boards, and both of its USB sockets point at the
table.

### Verifying the board matches this table

Top of the left column must read `3V3 3V3 RST 4 5 6 7`, bottom left `5V0 GND`.
If not, it is a different variant: read the rows off its own silkscreen.

## Full signal chain, four boards

AUX jacks -> PCM1808 (I2S ADC) -> source ESP32 (BT/AUX select) -> I2S -> EVDCDR
(Opus encode) -> link -> EVDCTR (WiFi) -> players. USB audio enters on the CDR
directly (its native USB port), bypassing the source board.

### Module 1: PCM1808 breakout (the purple board, silkscreen read from the photo)

Left edge, top to bottom: `FMT` (silkscreen looks like PMT), `MD1`, `MD0`, `GND`,
`3.3V`, `+5V`.
Right edge, top to bottom: `BCK`, `OUT` (DOUT), `LRC`, `SCK` (SCKI), `GND`,
`3.3V`.
Top edge: `RIN` and `LIN` analog inputs (two pads per channel).

| Module pin | Connect to | Why |
|---|---|---|
| `RIN` | right AUX jack signal | line in, AC coupled on board |
| `LIN` | left AUX jack signal | line in |
| analog GND pad | AUX jack sleeve / ground | reference |
| `+5V` | 5 V rail | analog supply (VA) |
| `GND` | common ground | |
| `3.3V` | **measure first**: if it reads 3.3 V with only +5V applied it is an LDO output (leave it), otherwise feed 3.3 V | digital supply |
| `FMT` | **GND** | I2S, 24-bit (high would be left-justified) |
| `MD1` | **GND** | with MD0 low = slave mode, fs autodetect |
| `MD0` | **GND** | see above (low/high = master 512fs, high/low = 384fs, high/high = 256fs) |
| `SCK` | source board GPIO13, **12.288 MHz** | the chip has no PLL; SCKI is mandatory even in slave mode |
| `BCK` | source board GPIO27 (shared with the CDR link) | bit clock, from the source |
| `LRC` | source board GPIO25 (shared with the CDR link) | frame clock, from the source |
| `OUT` | source board GPIO34 | 24-bit I2S data into the source |

`MD0`/`MD1` must be set before power-up, so tie them permanently to GND.

### Board 2: source ESP32 (classic, EnkelvoudSource)

| Function | Pin | Goes to |
|---|---|---|
| I2S out BCLK | GPIO27 | CDR J1-10 (GPIO17) **and** PCM1808 `BCK` |
| I2S out LRCK | GPIO25 | CDR J1-8 (GPIO15) **and** PCM1808 `LRC` |
| I2S out DATA | GPIO26 | CDR J1-9 (GPIO16) |
| I2S MCLK (new) | GPIO13 | PCM1808 `SCK`, 12.288 MHz (left column, same edge as 25/26/27/32/33/34) |
| I2S in DATA (new) | GPIO34 | PCM1808 `OUT` (frees the old analog AUX) |
| UART TX | GPIO33 | CTR J1-15 (GPIO9 = its RX) |
| UART RX | GPIO32 | CTR J1-16 (GPIO10 = its TX) |
| GND | — | common ground with both S3 boards |

GPIO34/35 were the analog AUX inputs; 34 becomes the ADC data line and 35 is free.

### Board 3: EVDCDR (coder, ESP32-S3)

| Function | Pin | Physical hole | Goes to |
|---|---|---|---|
| I2S in BCLK | GPIO17 | J1 row 10 | source GPIO27 |
| I2S in LRCK | GPIO15 | J1 row 8 | source GPIO25 |
| I2S in DATA | GPIO16 | J1 row 9 | source GPIO26 |
| Volume pot wiper | GPIO7 (ADC1_CH6) | J1 row 7 | pot middle lug |
| Pot ends | 3V3 / GND | J1 rows 1-2 / row 22 | pot outer lugs |
| Link TX | GPIO1 | J3 row 4 | CTR GPIO1 (its RX) |
| Link RX | GPIO2 | J3 row 5 | CTR GPIO2 (its TX) |
| Link READY | GPIO42 | J3 row 6 | CTR GPIO42 |
| Link ground | GND | J3 row 22 | CTR GND |
| USB audio (UAC) | GPIO20/19 | native USB socket | host PC |
| Flash/console | GPIO43/44 | CH343 USB socket | PC (COM9) |
| 5 V in | 5V0 / GND | J1 rows 21 / 22 | 5 V rail |

### Board 4: EVDCTR (transport, ESP32-S3)

| Function | Pin | Physical hole | Goes to |
|---|---|---|---|
| Link RX | GPIO1 | J3 row 4 | CDR GPIO1 (its TX) |
| Link TX | GPIO2 | J3 row 5 | CDR GPIO2 (its RX) |
| Link READY | GPIO42 | J3 row 6 | CDR GPIO42 |
| Link ground | GND | J3 row 22 | CDR GND |
| Source UART RX | GPIO9 | J1 row 15 | source GPIO33 (TX) |
| Source UART TX | GPIO10 | J1 row 16 | source GPIO32 (RX) |
| Flash/console | GPIO43/44 | CH343 USB socket | PC (COM22) |
| 5 V in | 5V0 / GND | J1 rows 21 / 22 | 5 V rail |

The transport board is the flipped one, so its J1 edge (source UART) ends up on
the outer right side and the J3 edge faces the coder board.

### Power

One 5 V supply (2 A is plenty) feeding all four boards in parallel plus the
PCM1808 analog rail. Do not power the source board from the coder board's 5V
pin: the S3 plus WiFi draws peaks near 350 mA and the trace is thin. Star the
grounds at the supply, not board to board.

### Enclosure layout

- **Base plate**, ~200 x 140 mm. Left third: PCM1808 at the far left against the
  AUX jacks; source ESP32 next to it. Middle: EVDCDR face up. Right third: the
  flipped EVDCTR, solder side up, on 12 mm standoffs so its module and USB
  shells clear the base.
- **The two S3 boards' J3 edges face each other across a 3 mm gap** - that is the
  only 4-wire run in the whole build, at rows 4/5/6/22.
- **Pot on the front panel**, three wires to the coder board's J1 rows 7, 3V3 and
  GND. Route them along the left wall.
- **Panel cut-outs**: the coder board's native USB (audio in from the host) and
  both CH343 sockets need to be reachable; put the CTR's USB over a cut-out in
  the base plate since it points down.
- **Antennas**: both S3 modules carry the antenna at the module end. Keep that
  end pointing at the same wall, at least 20 mm from the PSU, the AUX jacks and
  any metal; the flipped board's antenna faces the base plate, so give it the
  12 mm standoff gap and do not put a metal plate directly under it.
- **Heat**: vent slots above and below the coder board - the encoder plus its LDO
  are the only real heat sources.
- Twist each signal run with a ground return; keep the I2S run (source to coder)
  and the UART run (source to transport) physically apart, they are on opposite
  sides of the coder board anyway.

### Why GPIO13, not 22, for the MCLK

On a 38-pin classic ESP32 board the left column is
`3V3 EN 36 39 34 35 32 33 25 26 27 14 12 13 GND VIN` and GPIO22 sits on the
**right** column. Every other wire to the source board is on the left, so the
MCLK belongs there too: **GPIO13** (output capable, no strapping role, JTAG MTCK
that we do not use). Avoid GPIO12 (strapping, must be low at boot) and 14 (JTAG
MTMS, harmless but no better than 13).

### Volume pot: pin choice

Needs an ADC input plus 3V3 and GND. On the ESP32-S3:

- Keep the wiper on **GPIO7** (J1 row 7, ADC1_CH6) - already wired, no change.
- **Do not use GPIO14** (J1 row 20): row 21 directly above it is **5V0**, so a
  slip or a solder ball puts 5 V into the ADC pin.
- No three adjacent holes on either header give wiper + 3V3 + GND: 3V3 exists
  only at J1 rows 1-2, GND only at J1-22 and J3-1/21/22. Simplest tidy answer is
  to feed the pot from the enclosure 3V3 rail (the same one the PCM1808 uses)
  and run a single wiper wire to the board, with its ground to the ground bus.
- If the pot ever moves to the source board: use an **ADC1** pin - GPIO36 or
  GPIO39 (input-only, fine for a wiper). ADC2 (GPIO12-15, 25-27) is unusable
  while the BT radio is running. The pot value would then need to travel
  source -> transport -> coder, one extra protocol hop, for no gain.

### DLNA on the transport board: what it costs the link

If the transport board receives the DLNA stream it has to decode it, and then
something must encode it for the players. Sending PCM to the coder board and
getting Opus back over the same link:

| Path | Rate |
|---|---|
| PCM 48 kHz, 16-bit stereo | 192,000 B/s |
| + link framing (12 B per ~1 KB frame) | ~194,300 B/s |
| Opus 96 kbps back, 3 copies (current workaround) | ~36,000 B/s |
| **Total** | **~230,300 B/s** |
| Link at 2 Mbaud (10 bits/byte) | 200,000 B/s -> **does not fit** |
| Link at 3 Mbaud | 300,000 B/s -> 77 % used, fits |
| PCM at 24 kHz instead | ~97,000 B/s up -> 133,000 B/s total, fits at 2 Mbaud |

So with the present 2 Mbaud setting, PCM 48 kHz stereo plus Opus return is over
budget. Options, best first:

1. **Bump the link to 3 Mbaud** once the harness is soldered (3 mm wires plus a
   ground return). 3 Mbaud failed on the old long jumpers (~5 % corruption) but
   the short harness is a different electrical problem - test it with the CRC
   counters.
2. Drop DLNA playback to 24 kHz (12 kHz audio bandwidth - fine for speech,
   poor for music).
3. Give the transport board its own Opus encoder and keep the PCM off the link
   entirely. It has the CPU headroom (both cores idle 80 %+) but duplicates the
   encoder.

Joining TX and RX together does **not** help: a UART is serial, extra parallel
wires add no throughput, and tying two outputs together shorts them. Throughput
comes only from the baud rate.

## Server joining the network: room map adoption

A second server used to come up with an empty "Main Room" and the user had to
recreate rooms and drag every node again. Now:

- `GET /api/zones/raw` on the leader returns the room map in the exact NVS wire
  format (`id|name|volume|muted|ip,ip,...` per line).
- On boot, `maybeAdoptZonesFromLeader()` (EVDPeers.h, called from loop()) waits
  until 20 s and a leader is visible, then - **only if this server's layout is
  empty** (at most one room with no nodes) - pulls that map, parses it through
  the same parser NVS uses, and saves it locally.

A server that already has rooms is never overwritten. The node registration
itself still comes from the nodes (they re-register on the leader), which is why
the beacon already carried the fleet list.

## Resampling: where it happens, and the passthrough switch

Today the source board resamples the peer rate to a fixed 48 kHz and the coder
board's stage-1 resampler only corrects drift. The coder board already has the
machinery to do the conversion itself:

- stage 1 ratio = measured input rate / 48000, stage 2 = 48000 / opus rate
- the estimator is already burst-tolerant: a 30-52 kHz sanity band, a
  byte-counter fast commit for genuine changes, multi-window debounce before a
  rate is accepted, and EMA smoothing inside tolerance. A short "looks like
  32 kHz" artefact while a PC negotiates cannot commit; a real 44.1 <-> 48
  change commits in a few windows.
- audioRead / resample runs on core 0, the encoder on core 1.

To move the conversion off the source, set **EVD_SRC_PASSTHROUGH 1** in
`EnkelvoudSource/EVDBTBluetooth.h` (enabled since 2026-12-01). Two things had to
change for it to work, both in the source firmware:

1. `setOutputRate(peer)` makes the converter identity; without it the resampler
   stayed at 48 k while the clock moved.
2. `applyDetectedSourceRate()` / `serviceRateChangeWatchdog()` had been
   commented out by [restore-resampling]. They are back on under the switch, and
   the service now takes its target from `getOutputRate()` instead of the
   detector (`getDetectedInputRate()` returns 0 while unlocked, which made the
   first version silently clock 44.1 k audio at 48 k - an 8.8 % pitch error).

Measured with a PC peer: `I2S rate change: 48000 -> 44100 Hz`, coder
`in=44,098 Hz`, players 50.1 pkt/s with zero concealment over 60 s. It calls `setOutputRate(peer)` so the
converter goes identity and `applyDetectedSourceRate()` moves the I2S clock to
the native rate. It is off by default because the clock domain feeding the coder
board changes and that needs a listening test - the previous attempt at this was
reverted when the single-board S3 was at 76-91 % CPU and chased the peer
crystal; the coder board now sits at ~34 %/25 %.

## PCM1808 (AUX ADC) on the coder board

Wired to the coder board's open J1 edge (the side away from the transport
board). Slaves to this board: it supplies the 12.288 MHz system clock.

| PCM1808 pin | Coder GPIO | J1 row |
|---|---|---|
| SCK (SCKI, 12.288 MHz in) | GPIO9 | 15 |
| BCK | GPIO10 | 16 |
| LRC | GPIO11 | 17 |
| OUT (DOUT) | GPIO12 | 18 |
| FMT, MD1, MD0 | GND | - |
| +5V, GND | 5 V rail, ground | - |
| 3.3V | measure: LDO output or supply | - |

Bring-up lives in `setup_aux_adc()` (EVDAudio.h) on `I2S_NUM_1`, master, 48 kHz,
32-bit frames with MCLK out, behind `EVD_HAS_AUX_ADC` (default 0 so nothing is
driven until the board is attached).
