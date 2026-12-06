#pragma once
// ============================================================================
//  EVDLinkCtr.h - transport-board (EVDCTR) side of the CDR link
//
//  Owns:
//    - opusQueue fills from AUDIO frames (udpSendTask drains it as before)
//    - rawQueue -> CDR as PCM frames (DLNA fetch + USB UAC both produce there)
//    - the CTRL push (settings) and the STATUS pull (CDR telemetry)
//
//  The framing lives in EVDLink.h, which is shared byte-for-byte with EVDCDR:
//  if the two boards disagree about a frame, it is a build mismatch, not a
//  version negotiation.
// ============================================================================
#include "EVDLink.h"
#include <driver/uart.h>

// Forward declaration: EVDUsb.h is included later in the sketch, but the USB
// feed task below needs the symbol now.
inline size_t readServerUsbAudio(uint8_t *buf, size_t maxBytes);

// ---- Mirrored CDR telemetry (read by /api/state and /api/stats) -----------
struct CdrStatus {
  volatile bool     online     = false;
  volatile uint32_t lastMs     = 0;
  volatile uint32_t frames     = 0;
  volatile uint32_t sr         = 48000;
  volatile uint32_t encodeUs   = 0;
  volatile uint32_t drops      = 0;
  volatile uint32_t potPct     = 100;
  volatile uint32_t masterPct  = 100;
  volatile uint32_t complexity = 4;
  volatile uint32_t bitrate    = 96000;
  volatile uint32_t uptimeMs   = 0;
  volatile int      vbr        = 1;
  volatile int      vbrCon     = 1;
  volatile int      quiet      = 0;
  volatile int      eqOn       = 0;
  // [cdr-resources] The coder board's own core load and internal heap, so the
  // dashboard can show both boards side by side.
  volatile int      cpu0       = -1;
  volatile int      cpu1       = -1;
  volatile int      heapPct    = -1;
  volatile uint32_t heapFree   = 0;
  volatile uint32_t psramFree  = 0;
  // [usb-state] Coder board's UAC speaker running (host plugged into its OTG
  // port). Surfaced so selecting USB without a host is explainable.
  volatile bool     usbReady   = false;
  volatile int      psramPct   = -1;   // [psram-pct] coder board PSRAM used %
  float             inputHz    = 0.0f;
};
static CdrStatus g_cdr;

// ---- Wire-by-wire link diagnostics ----------------------------------------
// A single "link down" tells the operator nothing about which of the three
// wires is at fault. Each wire has an independent observation:
//
//   CDR -> CTR   STATUS frames arrive          -> g_cdr.online
//   CTR -> CDR   the CDR's received-CTRL count rises (it reports rc in STATUS)
//   READY        GPIO15 toggles               -> edge counter here
//   GND          not measurable; inferred from the data wires
//
// READY carries a free-running 1 Hz square wave from the CDR, so it proves
// the wire is connected even when both data directions are dead.
struct LinkHealth {
  volatile uint32_t readyEdges       = 0;
  volatile uint32_t readyLastEdgeMs  = 0;
  volatile int      readyLevel       = 0;
  volatile uint32_t cdrRxCtrl        = 0;
  volatile uint32_t cdrRxCtrlLastMs  = 0;
  volatile int      cdrLinkVersion   = -1;
};
static LinkHealth g_linkH;

// [link-fw-ota] Firmware-update ACK state reported by the coder board.
// [audio-dup-send] Capture timestamp of the last accepted audio frame, used to
// drop the duplicate copy the CDR sends over the lossy wire.
static uint32_t g_lastAudioIdx = 0;   // [audio-seq-from-cdr] last accepted frame

static volatile uint32_t g_fwAckOffset = 0;   // written to flash
static volatile uint32_t g_fwExpected  = 0;   // accepted into the queue
static volatile uint8_t  g_fwAckStatus = 0xFF;
static volatile uint32_t g_fwAckMs     = 0;

static uint8_t g_linkTx = pinLinkTx;
static uint8_t g_linkRx = pinLinkRx;
static uint8_t g_linkReadyPin = pinLinkReady;

inline bool linkCdrToCtrOk() { return g_cdr.online; }
inline bool linkCtrToCdrOk() {
  if (!g_cdr.online) return false;
  if (g_evdLink.txFrames == 0) return false;
  return (millis() - g_linkH.cdrRxCtrlLastMs) < 6000;
}
inline bool linkReadyOk() { return (millis() - g_linkH.readyLastEdgeMs) < 2500; }

// Set by every settings writer (mode switch, encoder POST, volume, quiet, EQ).
// The config task sends immediately when set, and once a second regardless.
static volatile bool g_linkCfgDirty = true;
static uint32_t      g_linkLastCfgMs = 0;

// ----------------------------------------------------------------------------
//  Tiny JSON readers (same contract as the CDR's: unknown keys are ignored)
// ----------------------------------------------------------------------------
inline int linkJsonInt(const char *js, const char *key, int dflt) {
  char pat[24];
  snprintf(pat, sizeof(pat), "\"%s\":", key);
  const char *p = strstr(js, pat);
  if (!p) return dflt;
  p += strlen(pat);
  while (*p == ' ') ++p;
  return atoi(p);
}

// ----------------------------------------------------------------------------
//  CTR -> CDR: settings
// ----------------------------------------------------------------------------
inline void linkBuildCtrlJson(char *out, size_t n) {
  const int cx = (g_pendingComplexity >= 0) ? (int)g_pendingComplexity
                                            : (int)currentOpusComplexity;
  const char *sg = (g_newSignal == OPUS_SIGNAL_VOICE) ? "voice"
                 : (g_newSignal == OPUS_SIGNAL_MUSIC) ? "music" : "auto";
  const char *ap = (g_newApplication == OPUS_APPLICATION_VOIP) ? "voip"
                 : (g_newApplication == OPUS_APPLICATION_AUDIO) ? "audio" : "lowdelay";

  // Ten bands, dB x10, so the payload stays integer-only.
  char gains[160];
  int  off = 0;
  gains[0] = 0;
  for (int i = 0; i < EQ_BAND_COUNT; ++i) {
    off += snprintf(gains + off, sizeof(gains) - (size_t)off, "%s%d",
                    i ? "," : "", (int)lroundf(gEq.gains[i] * 10.0f));
    if (off >= (int)sizeof(gains) - 8) break;
  }

  snprintf(out, n,
           "{\"mv\":%d,\"cx\":%d,\"br\":%ld,\"vb\":%d,\"vc\":%d,"
           "\"sg\":\"%s\",\"ap\":\"%s\",\"sr\":%u,\"qm\":%d,\"qe\":%d,"
           "\"src\":%d,\"g\":[%s]}",
           (int)masterVolume, cx, (long)g_newBitrate,
           (int)g_newVbr, (int)g_newVbrConstraint,
           sg, ap, (unsigned)g_opusSampleRate,
           quietModeEnabled ? 1 : 0, gEq.enabled ? 1 : 0,
           (int)serverInputSource, gains);
}

inline void linkSendCtrlNow() {
  char js[360];
  linkBuildCtrlJson(js, sizeof(js));
  evdLinkSendText(EVD_LINK_T_CTRL, js);
  g_linkCfgDirty   = false;
  g_linkLastCfgMs  = millis();
}

// ----------------------------------------------------------------------------
//  CDR -> CTR: audio + status
// ----------------------------------------------------------------------------
// [cdr-clock-bridge] The audio packets carry a timestamp, and the players use
// it to schedule playout against the SERVER's clock (they sync to it with
// clockSync/serverEpoch). That timestamp used to be the server's own millis.
// After the split it is the CDR's millis - a different epoch - so every frame
// looked ~1.8 s off and the players discarded all of it (framesDiscarded rose
// by one per frame, playoutHeadroomMs came out negative, and the room was
// silent even though packets arrived). Translate the CDR's stamp into this
// board's clock with a slowly-tracked offset: the frame spacing stays exactly
// as captured (jitter-free), only the epoch moves.
static int32_t  g_cdrClockOffsetMs = 0;
static bool     g_cdrClockOffsetValid = false;

inline uint32_t ctrBridgeCdrStamp(uint32_t cdrMs, uint32_t rxMs) {
  const int32_t raw = (int32_t)(rxMs - cdrMs);   // epoch difference + transit
  // [bridge-min-filter] The epoch difference between the two boards is a
  // constant (both are free-running millis counters) and every millisecond
  // added to `raw` is queueing or bus delay, never a negative. The old 1/64
  // EMA converged to the MEAN, so the reference absorbed whatever delay the
  // system happened to have at boot: after a restart the same audio could
  // report 5 ms or 55 ms depending on which frame seeded it, and because the
  // players size their queue from (buffer - transit), a phantom 50 ms also
  // stole 2-3 frames of buffer and made stutter more likely.
  //
  // A minimum over the last second (50 frames) is the right estimator: it
  // locks onto the fastest frame, which is the closest thing to the true offset
  // that exists. Crystal drift is still followed, because the window keeps
  // rolling.
  static int32_t g_bridgeRing[48];
  static int     g_bridgeIdx = 0;
  static int     g_bridgeCount = 0;
  if (!g_cdrClockOffsetValid) {
    g_cdrClockOffsetMs    = raw;
    g_cdrClockOffsetValid = true;
  } else {
    g_bridgeRing[g_bridgeIdx] = raw;
    g_bridgeIdx = (g_bridgeIdx + 1) % 48;
    if (g_bridgeCount < 48) g_bridgeCount++;
    int32_t best = raw;
    for (int i = 0; i < g_bridgeCount; i++) {
      if (g_bridgeRing[i] < best) best = g_bridgeRing[i];
    }
    g_cdrClockOffsetMs = best;
  }
  return (uint32_t)((int32_t)cdrMs + g_cdrClockOffsetMs);
}

// [audio-dup-window] De-duplicating only against the LAST frame index is enough
// for back-to-back copies, but not for a copy that arrives a few frames late
// (the delayed-duplicate scheme): that one would look like an out-of-order
// frame and be forwarded, where the player discards it in the thousands. Keep
// the last 8 indices instead, so a late copy of a frame we already took is
// dropped, while a late copy whose ORIGINAL was lost is still forwarded.
static uint32_t g_seenAudioIdx[8] = {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
                                     0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
                                     0xFFFFFFFFu, 0xFFFFFFFFu};
static uint8_t  g_seenAudioPos = 0;

inline bool ctrAudioIdxDuplicate(uint32_t idx) {
  for (int i = 0; i < 8; i++) {
    if (g_seenAudioIdx[i] == idx) return true;
  }
  g_seenAudioIdx[g_seenAudioPos] = idx;
  g_seenAudioPos = (uint8_t)((g_seenAudioPos + 1) & 7);
  return false;
}

inline void ctrLinkRx(uint8_t type, const uint8_t *payload, uint16_t len, uint32_t seq) {
  if (type == EVD_LINK_T_FW) {
    // [link-fw-ota] The coder board reports how many bytes it has written.
    if (len >= 10 && payload[0] == EVD_FW_SUB_ACK) {
      g_fwAckOffset = (uint32_t)payload[1] | ((uint32_t)payload[2] << 8) |
                      ((uint32_t)payload[3] << 16) | ((uint32_t)payload[4] << 24);
      g_fwExpected  = (uint32_t)payload[5] | ((uint32_t)payload[6] << 8) |
                      ((uint32_t)payload[7] << 16) | ((uint32_t)payload[8] << 24);
      g_fwAckStatus = payload[9];
      g_fwAckMs     = millis();
    }
    return;
  }
  if (type == EVD_LINK_T_AUDIO) {
    if (len <= 8 || !opusQueue) return;
    OpusPacket pkt;
    const uint16_t n = (uint16_t)(len - 8);
    if (n > sizeof(pkt.data)) return;
    // [latency-clock-domain] The CDR's captured_ms is on the CDR's millis
    // clock; subtracting it from this board's millis() wraps to ~4.29e9 and
    // the report's latency column showed hundreds of millions of ms. Stamp
    // arrival here instead: latency then measures link-receive -> send, which
    // is the part this board actually controls.
    pkt.rx_ms = millis();
    const uint32_t cdrStamp = (uint32_t)payload[0] | ((uint32_t)payload[1] << 8) |
                              ((uint32_t)payload[2] << 16) | ((uint32_t)payload[3] << 24);
    const uint32_t cdrIdx   = (uint32_t)payload[4] | ((uint32_t)payload[5] << 8) |
                              ((uint32_t)payload[6] << 16) | ((uint32_t)payload[7] << 24);

    // [audio-dup-send] Second/third copy of a frame we already took: ignore it
    // BEFORE the clock bridge so the offset is not trained three times.
    if (ctrAudioIdxDuplicate(cdrIdx)) return;
    // [cdr-clock-bridge] Put the stamp on THIS board's clock before it becomes
    // the UDP header timestamp the players schedule against.
    pkt.captured_ms = ctrBridgeCdrStamp(cdrStamp, pkt.rx_ms);
    memcpy(pkt.data, payload + 8, n);
    pkt.len = (int)n;
    // [audio-seq-from-cdr] The coder board's frame index IS the UDP sequence
    // number, so a frame lost in flight leaves a real gap for the player to
    // conceal instead of a silently shortened timeline.
    pkt.seq = cdrIdx;
    (void)seq;
    // Same backpressure rule as the old encoder: dropping the newest frame is
    // better than blocking the link task.
    // [opus-backlog-cap] A standing queue delays EVERY frame by its own depth.
    // The 2026-12-05 TV session held 12 frames (240 ms) permanently: arrivals
    // were bursty, departures were paced, and because the average rates matched
    // the backlog never drained - every node ran 100 ms late with an empty
    // queue. Dropping the OLDEST frame when the queue is deep bounds the delay
    // at a few frames and costs one frame at the peak of a burst, which the
    // player conceals. Dropping the newest (the old rule) leaves the backlog.
    #ifndef EVD_OPUS_MAX_BACKLOG
    // 6, not 3: the coder sends two copies per frame (one immediate, one 40 ms
    // later), so arrivals come in pairs and a 3-frame ceiling clipped the peak
    // of every burst - ~9 dropped frames a minute, each a 20 ms hole the player
    // hears as a glitch. 6 still bounds the standing delay at 120 ms, which is
    // well inside the 300 ms buffer.
    #define EVD_OPUS_MAX_BACKLOG 6
    #endif
    if (uxQueueMessagesWaiting(opusQueue) > EVD_OPUS_MAX_BACKLOG) {
      OpusPacket stale;
      if (xQueueReceive(opusQueue, &stale, 0) == pdTRUE) statOpusDropped++;
    }
    if (xQueueSend(opusQueue, &pkt, 0) != pdTRUE) statOpusDropped++;
    else {
      statOpusEncoded++;
      g_cdr.frames++;
    }
    return;
  }

  if (type == EVD_LINK_T_STATUS) {
    char js[EVD_LINK_MAX_PAYLOAD + 1];
    const uint16_t n = len < EVD_LINK_MAX_PAYLOAD ? len : EVD_LINK_MAX_PAYLOAD;
    memcpy(js, payload, n);
    js[n] = 0;

    const uint32_t lastSr = g_cdr.sr;
    g_cdr.sr         = (uint32_t)linkJsonInt(js, "sr", (int)g_cdr.sr);
    g_cdr.encodeUs   = (uint32_t)linkJsonInt(js, "us", 0);
    g_cdr.drops      = (uint32_t)linkJsonInt(js, "drop", 0);
    g_cdr.potPct     = (uint32_t)linkJsonInt(js, "pot", 100);
    g_cdr.masterPct  = (uint32_t)linkJsonInt(js, "mv", 100);
    g_cdr.complexity = (uint32_t)linkJsonInt(js, "cx", 4);
    g_cdr.bitrate    = (uint32_t)linkJsonInt(js, "br", 96000);
    g_cdr.vbr        = linkJsonInt(js, "vb", 1);
    g_cdr.vbrCon     = linkJsonInt(js, "vc", 1);
    g_cdr.quiet      = linkJsonInt(js, "qm", 0);
    g_cdr.eqOn       = linkJsonInt(js, "qe", 0);
    g_cdr.cpu0       = linkJsonInt(js, "c0", -1);
    g_cdr.cpu1       = linkJsonInt(js, "c1", -1);
    g_cdr.heapPct    = linkJsonInt(js, "hp", -1);
    g_cdr.heapFree   = (uint32_t)linkJsonInt(js, "h", 0);
    g_cdr.psramFree  = (uint32_t)linkJsonInt(js, "pf", 0);
    const uint32_t rc = (uint32_t)linkJsonInt(js, "rc", 0);
    if (rc != g_linkH.cdrRxCtrl) {
      g_linkH.cdrRxCtrl       = rc;
      g_linkH.cdrRxCtrlLastMs = millis();
    }
    g_linkH.cdrLinkVersion = linkJsonInt(js, "lv", -1);
    g_cdr.usbReady       = linkJsonInt(js, "usb", 0) != 0;
    g_cdr.psramPct       = linkJsonInt(js, "pp", -1);
    g_cdr.uptimeMs   = (uint32_t)linkJsonInt(js, "up", 0);
    g_cdr.inputHz    = (float)atof(strstr(js, "\"inHz\":") ? strstr(js, "\"inHz\":") + 7 : "0");

    g_cdr.lastMs = millis();
    if (!g_cdr.online) {
      g_cdr.online = true;
      LOGI("link: CDR online (fw up %lu ms)", (unsigned long)g_cdr.uptimeMs);
    }

    // /api/stats reports the measured source rate; it is measured on the CDR
    // now, so mirror it. Guarded to the same 30..52 kHz sanity band the old
    // estimator used, so a garbage status frame cannot poison the field.
    if (g_cdr.inputHz > 30000.0f && g_cdr.inputHz < 52000.0f) {
      g_sourceSampleRate = (uint32_t)(g_cdr.inputHz + 0.5f);
    }

    // Adopt the values the CDR is actually running, so /api/state and the
    // node-facing host_audio_sync tell the truth even if a CTRL frame was
    // dropped.
    currentOpusComplexity = (int)g_cdr.complexity;
    gAvgEncodeUs          = g_cdr.encodeUs;
    statOpusDropped       = g_cdr.drops;
    if (g_cdr.sr != lastSr && (g_cdr.sr == 48000 || g_cdr.sr == 24000)) {
      g_opusSampleRate = g_cdr.sr;
      g_opusRateChangeNeedsBroadcast = true;
      LOGI("link: CDR decoder rate now %u Hz", (unsigned)g_cdr.sr);
    }
    return;
  }
}

// ----------------------------------------------------------------------------
//  Tasks
// ----------------------------------------------------------------------------
// 1 Hz STATUS watchdog is implicit: the task below also flips g_cdr.online off
// when the CDR has been silent for 3 s, so the dashboard can say so.
inline void ctrLinkStatusTask(void *) {
  for (;;) {
    if (g_cdr.online && (millis() - g_cdr.lastMs > 3000)) {
      g_cdr.online = false;
      LOGW("link: CDR silent for 3 s (last status %lu ms ago)",
           (unsigned long)(millis() - g_cdr.lastMs));
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

// Sample the READY wire. 25 ms is 40 Hz against a 1 Hz beacon, so an edge can
// never be missed for long, and the cost is one digitalRead per tick.
inline void ctrLinkReadyTask(void *) {
  pinMode(g_linkReadyPin, INPUT_PULLDOWN);
  int last = digitalRead(g_linkReadyPin);
  g_linkH.readyLevel = last;
  for (;;) {
    const int v = digitalRead(g_linkReadyPin);
    g_linkH.readyLevel = v;
    if (v != last) {
      last = v;
      g_linkH.readyEdges++;
      g_linkH.readyLastEdgeMs = millis();
    }
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}

// CTR -> CDR settings: send on change (immediately) and once a second so a
// CDR reboot recovers its settings without the operator touching anything.
inline void ctrLinkCfgTask(void *) {
  for (;;) {
    const uint32_t now = millis();
    if (g_linkCfgDirty || (now - g_linkLastCfgMs) > 1000) linkSendCtrlNow();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// rawQueue -> CDR PCM frames. Both DLNA (EVDDLNA.h) and the USB feed below
// produce RawChunk into rawQueue, exactly like the merged firmware's
// audioProcessingTask did - it is just forwarded instead of encoded locally.
inline void ctrLinkPcmTask(void *) {
  RawChunk rc;
  for (;;) {
    if (xQueueReceive(rawQueue, &rc, pdMS_TO_TICKS(20)) != pdTRUE) continue;
    if (!g_cdr.online) continue;          // nobody to encode it
    if (rc.len == 0 || rc.len > sizeof(rc.data)) continue;
    uint8_t buf[4 + sizeof(rc.data)];
    buf[0] = (uint8_t)(rc.captured_ms & 0xFF);
    buf[1] = (uint8_t)((rc.captured_ms >> 8) & 0xFF);
    buf[2] = (uint8_t)((rc.captured_ms >> 16) & 0xFF);
    buf[3] = (uint8_t)((rc.captured_ms >> 24) & 0xFF);
    memcpy(buf + 4, rc.data, rc.len);
    if (!evdLinkSend(EVD_LINK_T_PCM, buf, (uint16_t)(rc.len + 4))) {
      // Link queue full: drop, same policy as the Opus direction.
      statRawDropped++;
    }
  }
}

// USB UAC capture stays on the CTR (the USB port is wired here) and is
// forwarded to the CDR for encoding. Mirrors the USB branch of the old
// audioReadTask.
inline void ctrUsbFeedTask(void *) {
  uint8_t buf[I2S_READ_CHUNK_BYTES];
  for (;;) {
    if (serverInputSource != SRC_FROM_USB) {
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    const size_t n = readServerUsbAudio(buf, sizeof(buf));
    if (n == 0) { vTaskDelay(1); continue; }
    RawChunk rc;
    rc.len = (uint32_t)n;
    rc.captured_ms = millis();
    memcpy(rc.data, buf, n);
    if (xQueueSend(rawQueue, &rc, 0) != pdTRUE) statRawDropped++;
  }
}

// ----------------------------------------------------------------------------
//  Setup: replaces setup_queues_and_tasks() on this board
// ----------------------------------------------------------------------------
inline void setup_link_queues_and_tasks() {
  // opusQueue: link RX -> udpSendTask (16 slots = 320 ms, unchanged).
  opusQueue = xQueueCreate(OPUS_QUEUE_LEN, sizeof(OpusPacket));
  // rawQueue: DLNA + USB -> link PCM TX. 4 slots is plenty: the link
  // forwards at line rate and the CDR's own rawQueue absorbs jitter.
  rawQueue  = xQueueCreate(4, sizeof(RawChunk));
  if (!opusQueue || !rawQueue) {
    LOGE("link: queue create failed (heap %u)", (unsigned)ESP.getFreeHeap());
    return;
  }

  g_linkTx = pinLinkTx; g_linkRx = pinLinkRx; g_linkReadyPin = pinLinkReady;
  if (!evdLinkBegin(g_linkRx, g_linkTx, ctrLinkRx, 4, 5)) {
    LOGE("link: begin failed");
    return;
  }

  // [core-map-ctr] WiFi/lwIP owns core 0 (udpSend, AsyncTCP, clock sync, OTA).
  // Everything else - the link parser, the PCM forwarder, the USB feed - runs
  // on core 1 with loop(), which is what this board exists to keep separate.
  //
  // udpSendTask used to be created by the merged firmware's
  // setup_queues_and_tasks(); it is the *only* consumer of opusQueue, so it
  // has to be started here or nothing would ever leave the box.
  BaseType_t rc = xTaskCreatePinnedToCore(udpSendTask, "udpSend", 8192, nullptr,
                                          3, nullptr, 1);
  if (rc != pdPASS) LOGE("FAILED to create udpSendTask (rc=%d)", (int)rc);

  xTaskCreatePinnedToCore(ctrLinkCfgTask,    "linkCfg",   4096, nullptr, 3, nullptr, 1);
  xTaskCreatePinnedToCore(ctrLinkStatusTask, "linkStat",  3072, nullptr, 2, nullptr, 1);
  xTaskCreatePinnedToCore(ctrLinkPcmTask,    "linkPcm",   5120, nullptr, 4, nullptr, 1);
  xTaskCreatePinnedToCore(ctrUsbFeedTask,    "usbFeed",   4096, nullptr, 5, nullptr, 1);
  xTaskCreatePinnedToCore(ctrLinkReadyTask,  "linkReady", 2560, nullptr, 2, nullptr, 1);

  LOGI("link: %d baud, RX=%d TX=%d READY=%d, CDR link up (core 1)",
       EVD_LINK_BAUD, g_linkRx, g_linkTx, g_linkReadyPin);
}
