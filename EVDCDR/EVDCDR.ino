// ============================================================================
//  EVDCDR - Enkelvoud Coder board (ESP32-S3 N16R8)
//
//  Board 2 of the three-board stack:
//
//      (1) EnkelvoudSource ESP32   Bluetooth receiver, PCM over I2S
//      (2) EVDCDR (this sketch)    I2S in -> resample -> EQ -> quiet ->
//                                  volume -> Opus -> framed UART
//      (3) EVDCTR                  everything with a network stack
//
//  The CDR has NO WiFi and NO web server by design: it exists so the encoder
//  and the volume pot stop sharing a core with lwIP, and so a network storm
//  on the transport board cannot starve opus_encode().
//
//  ---- Pins (unchanged from the merged server for BT in + pot) --------------
//
//      GPIO17  I2S BCLK   (from source GPIO27)      pinBtBclk
//      GPIO15  I2S LRC    (from source GPIO25)      pinBtLrc
//      GPIO16  I2S DIN    (from source GPIO26)      pinBtDin
//      GPIO7   volume pot (analog, 3.3 V)
//      GPIO4   link RX    <- EVDCTR TX (GPIO17)
//      GPIO5   link TX    -> EVDCTR RX (GPIO16)
//      GPIO6   link READY -> EVDCTR (GPIO15), high while frames flow
//
//  Note on the link pins: the old firmware listed 4/5/6 as DAC out pins, but
//  no I2S output was ever installed - they were declared and unused. The CDR
//  side of the link takes them so the BT I2S pins can stay exactly where the
//  source board is already wired.
//
//  ---- What the CDR does NOT decide -----------------------------------------
//
//  Every user-visible setting - encoder params, quiet mode, EQ gains, master
//  volume - is owned by EVDCTR (it has the dashboard, NVS and the fleet) and
//  arrives here as a CTRL frame. The CDR applies it to the next frame and
//  echoes the applied values back in its 1 Hz STATUS frame, so the dashboard
//  always shows what is actually running.
// ============================================================================

#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <esp_heap_caps.h>
#include <driver/i2s.h>
#include "opus.h"

// [usb-on-cdr] The USB Audio Class device now lives here: the CTR has no USB
// capture at all, so a host playing to "USB Speaker mode" is recorded by this
// board directly (no PCM hop over the link). The USB port is the board's
// second USB-C connector (GPIO19/20); the console stays on the CH343 UART.
#define EVD_HAS_USB_DEVICE_LIB 1

// ============================================================================
//  Config (mirrors EnkelvoudServer's constants so the copied headers compile)
// ============================================================================
static const char *DEFAULT_WIFI_STA_SSID     = "";
static const char *DEFAULT_WIFI_STA_PASSWORD = "";
static const char *default_ap_ssid           = "Enkelvoud CDR";
static const char *default_ap_password       = "";

#ifndef EVD_FW_VERSION
#define EVD_FW_VERSION "1.0.1"   // link RX flood guard + pull-up, pot optional
#endif
#define FW_VERSION       EVD_FW_VERSION
static const char *SETTINGS_VERSION = "v1.0.0";

// ---- Pins ------------------------------------------------------------------
// [pins-unchanged-bt] Same three pins the source board is already wired to.
// [i2s-harness-order] The source board's I2S outputs are 25 = LRC, 26 = DOUT,
// 27 = BCLK (EVDBTConfig.h), and the harness is wired 25->15, 26->16, 27->17.
// That put the word clock into this board's bit-clock input and the data line
// into its word-clock input, so the receiver never locked and produced ~1
// frame every 30 s instead of 50/s. The pins below are chosen to match the
// harness as built: the pad that receives the source's BCLK is whichever one
// the harness lands on, not the one the old docs assumed.
static const int pinBtBclk    = 17;   // <- source GPIO27 BCLK
static const int pinBtLrc     = 15;   // <- source GPIO25 LRC/WS
static const int pinBtDin     = 16;   // <- source GPIO26 DOUT/DATA

static const int pinVolumePot = 7;

// [pot-invert] Set to 1 when the pot is wired with 3V3 at the LOW end (the
// reading falls as you turn it up). The boot banner and the 5 s [STAT] line
// print raw counts, so the direction is verifiable without a meter.
#ifndef POT_ADC_INVERT
#define POT_ADC_INVERT 0
#endif

// [pot-disabled] Set to 0 to take the hardware pot out of the signal path
// while the rest of the split is brought up: the ADC is never read and
// potVolume stays at 100 %, so the dashboard master volume is the only gain.
// Set back to 1 once the pot wiring is confirmed (see the [POT] log line,
// which prints raw counts and millivolts).
#ifndef POT_ENABLED
#define POT_ENABLED 1
#endif

// [pot-full-scale] The wiper tops out at the board's real 3V3 rail (measured
// 3126 mV), so scaling by 3300 made a fully clockwise pot read 95 % and the
// squared curve then reported 90 %. Calibrate to the measured top instead;
// adjust if a different pot/rail is fitted.
#ifndef POT_FULL_MV
#define POT_FULL_MV 3130
#endif

// [harness-layout] Which edge of the coder board carries the link depends on
// how the two boards are mounted. Both ESP32-S3-DevKitC-1 boards have
// GPIO4/5/6 on J1 (the left edge when the antenna is up), so:
//
//   0 = boards held apart with jumpers/loose wires (current bench setup):
//       both boards use GPIO4/5/6 on their own J1 edge.
//   1 = side-by-side face-up build, coder board on the LEFT: its right-hand
//       edge (J3) faces the transport board's left-hand edge (J1), so the
//       facing rows pair GPIO1<->GPIO4, GPIO2<->GPIO5, GPIO42<->GPIO6.
//       The transport board keeps 4/5/6 unchanged.
//
// J3 top-to-bottom is: GND, TX(U0TXD), RX(U0RXD), 1, 2, 42, 41, 40, ...
// so the three link holes are the 4th, 5th and 6th from the antenna end.
// How many times each audio frame is written to the link. 1 = normal. >1 only
// makes sense on a known-bad wire: it costs that many times the link bandwidth
// and competes with the OTA path.
#ifndef EVD_AUDIO_COPIES
#define EVD_AUDIO_COPIES 1
#endif

#ifndef EVD_CDR_HARNESS_J3
#define EVD_CDR_HARNESS_J3 2
#endif

#if EVD_CDR_HARNESS_J3 == 2
// Rows 7/8/9 - further from the antenna end, JTAG pins, not strapping.
static const int pinLinkTx    = 41;   // row 7 on J3  -> CTR GPIO40 (its RX)
static const int pinLinkRx    = 40;   // row 8 on J3  <- CTR GPIO41 (its TX)
static const int pinLinkReady = 39;   // row 9 on J3  -> CTR GPIO39 (READY)
#elif EVD_CDR_HARNESS_J3 == 1
static const int pinLinkTx    = 1;    // row 4 on J3  -> CTR GPIO4 (its RX)
static const int pinLinkRx    = 2;    // row 5 on J3  <- CTR GPIO5 (its TX)
static const int pinLinkReady = 42;   // row 6 on J3  -> CTR GPIO6 (READY)
#else
// [pins-link-cdr] Freed DAC pins, see the header note.
static const int pinLinkTx    = 5;
static const int pinLinkRx    = 4;
static const int pinLinkReady = 6;
#endif

// ---- Audio format ----------------------------------------------------------
#define SOURCE_SAMPLE_RATE      48000
#define OPUS_SAMPLE_RATE_48K    48000
#define OPUS_SAMPLE_RATE_24K    24000
#define OPUS_SAMPLE_RATE_DEFAULT OPUS_SAMPLE_RATE_48K
#define OPUS_FRAME_MS           20
#define CHANNELS                2
#define OPUS_BITRATE            96000
#define OPUS_MAX_PACKET_BYTES   1024
// [aux-adc-pins] PCM1808 analog->digital board (AUX in), wired to the coder
// board's open J1 edge. These are the holes to solder, counted from the
// antenna end: row 15 = GPIO9 (SCKI), 16 = GPIO10 (BCK), 17 = GPIO11 (LRC),
// 18 = GPIO12 (DOUT). The module runs in slave mode (FMT/MD1/MD0 -> GND) and
// takes its 12.288 MHz system clock from this board on SCKI.
//
// Off by default: nothing is driven until the ADC is actually attached.
#ifndef EVD_HAS_AUX_ADC
#define EVD_HAS_AUX_ADC 0
#endif
static const int pinAuxSck = 9;    // J1 row 15 -> PCM1808 SCK  (12.288 MHz)
static const int pinAuxBck = 10;   // J1 row 16 -> PCM1808 BCK
static const int pinAuxLrc = 11;   // J1 row 17 -> PCM1808 LRC
static const int pinAuxDin = 12;   // J1 row 18 <- PCM1808 OUT (DOUT)

#define I2S_PORT_IN             I2S_NUM_0
#define I2S_PORT_OUT            I2S_NUM_1
#define I2S_READ_CHUNK_BYTES    1024
#define RAW_QUEUE_LEN           16
#define OPUS_QUEUE_LEN          16
#define ENCODE_QUEUE_LEN        4
#define ENCODE_STACK_BYTES      24576
#define PENDING_MAX_FRAMES      4096
#define AUDIO_BUFFER_MIN_MS     20
#define AUDIO_BUFFER_MAX_MS     300

// ---- UDP/network constants the copied headers reference --------------------
#define AUDIO_UDP_PORT      4202
#define CTRL_UDP_PORT       4203
#define CLOCK_SYNC_UDP_PORT 4204
#define MAX_UDP_SUBSCRIBERS 16
#define MAX_SEND_FAILURES_BEFORE_SKIP 10
#define DISCOVERY_PORT      4201
#define DISCOVERY_MAGIC_REQ "ENKELVOUDP/1 DISCOVER"
#define DISCOVERY_MAGIC_RPY "ENKELVOUDP/1 SERVER"
#define AUDIO_PROTO_MAGIC   0xE1D0
#define AUDIO_PROTO_VERSION 2
#define AUDIO_HDR_MAGIC_BYTES       2
#define AUDIO_HDR_VERSION_BYTES     1
#define AUDIO_HDR_FLAGS_BYTES       1
#define AUDIO_HDR_SEQ_BYTES         4
#define AUDIO_HDR_CAPTURED_MS_BYTES 4
#define AUDIO_HEADER_BYTES 12
#define EVD_USB_VID 0x303a
#define EVD_USB_PID 0x40e0
static const char *MAIN_ZONE_ID = "main";
static const unsigned long NVM_SAVE_DELAY_MS       = 5000;
static const unsigned long PLAYER_STALE_TIMEOUT_MS = 70000;

// ---- Logging ---------------------------------------------------------------
#define LOG_BAUD 115200
// gSerialLogLevel and evdLogPrintf() live in EVDState.h (this sketch includes
// it below); only the level-gated macros belong here.
#define LOGI(fmt, ...) do { if (gSerialLogLevel >= 3) evdLogPrintf('I', fmt, ##__VA_ARGS__); } while (0)
#define LOGW(fmt, ...) do { if (gSerialLogLevel >= 2) evdLogPrintf('W', fmt, ##__VA_ARGS__); } while (0)
#define LOGE(fmt, ...) do { if (gSerialLogLevel >= 1) evdLogPrintf('E', fmt, ##__VA_ARGS__); } while (0)

// ============================================================================
//  POD structs (EVDState.h and the copied audio headers reference these)
// ============================================================================
struct RawChunk {
  uint8_t  data[I2S_READ_CHUNK_BYTES];
  uint32_t len;
  uint32_t captured_ms;
};

struct OpusPacket {
  uint8_t  data[OPUS_MAX_PACKET_BYTES];
  int      len;
  uint32_t captured_ms;
  uint32_t seq;
};

struct EncodeFrame {
  int16_t  pcm[OPUS_SAMPLE_RATE_48K / (1000 / OPUS_FRAME_MS) * CHANNELS];
  uint32_t captured_ms;
  uint32_t seq;
  uint16_t samples;
};

struct Subscriber {
  String   ip;
  String   name;
  unsigned long lastSeenMs = 0;
  uint8_t  consecutiveSendFailures = 0;
  int  declaredAudioProtocolVersion   = -1;
  int  negotiatedAudioProtocolVersion = 0;
  bool audioCompatible                = false;
  bool hasCompletedClockSync          = false;
  bool provisional                    = false;
  uint32_t cooldownUntilMs            = 0;
};

struct PlayerNode {
  String name;
  String ip;
  String version;
  unsigned long lastSeenMs;
  int    declaredAudioProtocolVersion;
  int    negotiatedAudioProtocolVersion;
  bool   audioCompatible;
  String audioCompatReason;
};

struct Zone {
  String id;
  String name;
  int volume;
  bool muted;
  std::vector<String> nodeIps;
};

struct NodePerf {
  String ip;
  uint32_t latencyMs;
  uint32_t queueDepth;
  uint32_t target;
  uint16_t rebuffers;
  unsigned long updatedMs;
  bool hasData;
};

struct AudioCompatDecision {
  bool        compatible;
  int         negotiatedProtocolVersion;
  const char *reason;
};

// [cdr-link-pcm-queue] Declared before the audio header: audioProcessingTask()
// drains it alongside rawQueue.
QueueHandle_t linkPcmQueue = nullptr;

// ============================================================================
//  Headers
// ============================================================================
#include "EVDState.h"
#include "EVDHelpers.h"
#include "EVDEq.h"
#include "EVDUsb.h"     // [usb-on-cdr] UAC device lives on this board now
#define EVD_LINK_CORE 0   // [core-map-cdr] link tasks with the rest of the non-Opus work
#include "EVDLink.h"
#include "EVDFwUpd.h"   // OTA image received over the link

// [cdr-send-fwd] EVDAudio.h's encode task calls this, so the declaration has
// to exist before the header is pulled in.
inline void cdrSendAudio(const OpusPacket &pkt);

#include "EVDAudio.h"

// ============================================================================
//  CDR state
// ============================================================================
static TaskHandle_t      g_encodeTaskHandle = nullptr;
static int8_t            g_cdrCpu0        = -1;
static int8_t            g_cdrCpu1        = -1;
static volatile uint16_t g_potRaw          = 0;
static volatile uint16_t g_potMv           = 0;
static volatile uint8_t  g_potPctLive      = 0;
static volatile uint32_t g_cdrFramesSent   = 0;
static volatile uint32_t g_cdrLastStatusMs = 0;
static volatile bool     g_cdrStreaming    = false;
static volatile uint32_t g_cdrCtrlFrames   = 0;

// ============================================================================
//  Volume pot (moved verbatim from EVDMain.h; same curve, same filtering)
// ============================================================================
inline uint8_t potCurveToVolume(int potPct) {
  if (potPct < 0)   potPct = 0;
  if (potPct > 100) potPct = 100;
  const float x = (float)potPct / 100.0f;
  float y = x * x * 100.0f;
  if (y < 0.0f)   y = 0.0f;
  if (y > 100.0f) y = 100.0f;
  return (uint8_t)(y + 0.5f);
}

inline void serviceVolumePot() {
  static uint32_t lastReadMs   = 0;
  static float    smoothedPct  = -1.0f;
  static int      lastPrintPct = -1;

  uint32_t now = millis();
  if (now - lastReadMs < 25) return;
  lastReadMs = now;

  const int N = 8;
  uint32_t accMv = 0, accRaw = 0;
  for (int i = 0; i < N; ++i) {
    accMv  += (uint32_t)analogReadMilliVolts(pinVolumePot);
    accRaw += (uint32_t)analogRead(pinVolumePot);
  }
  const float mv  = (float)accMv / (float)N;
  const uint16_t raw = (uint16_t)(accRaw / N);
  float pct = (mv * 100.0f) / (float)POT_FULL_MV;
  if (POT_ADC_INVERT) pct = 100.0f - pct;
  if (pct < 0.0f)   pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;

  const float NOISE_BAND = 1.5f;
  const float ALPHA_FAST = 0.70f;
  const float ALPHA_SLOW = 0.15f;
  if (smoothedPct < 0.0f) smoothedPct = pct;
  else {
    float delta = pct - smoothedPct;
    float a = (fabsf(delta) > NOISE_BAND) ? ALPHA_FAST : ALPHA_SLOW;
    smoothedPct += a * delta;
  }

  int     potPct = (int)(smoothedPct + 0.5f);
  uint8_t newVol = potCurveToVolume(potPct);
  potVolume      = newVol;
  g_potRaw       = raw;
  g_potMv        = (uint16_t)mv;
  g_potPctLive   = (uint8_t)potPct;

  if (lastPrintPct >= 0 && abs(potPct - lastPrintPct) < 2) return;
  lastPrintPct = potPct;
  LOGI("[POT] GPIO%d: raw=%u (%u mV) -> pos %d%% -> vol %u%%",
       pinVolumePot, (unsigned)raw, (unsigned)g_potMv, potPct, (unsigned)newVol);
}

// ============================================================================
//  Link: audio out
// ============================================================================
inline void cdrSendAudio(const OpusPacket &pkt) {

  // [fw-takes-priority] While a firmware image is being received, audio copies
  // would saturate the link TX queue (3 copies x 50 fps) and starve the OTA
  // acks/chunks: the transfer crawled at ~7 KB/s and kept hitting a full
  // queue. The update is a few seconds of silence; the link is better spent
  // on it.
  if (g_fwStatus == 0) return;
  // [audio-seq-from-cdr] Payload: captured_ms(4) + frame index(4) + Opus.
  // The index is this board's own monotonic frame counter, so the CTR can use
  // it as the UDP sequence number. That makes a frame genuinely lost on the
  // wire show up as a sequence gap at the player (which then conceals) instead
  // of being silently skipped - see TODO item 3.
  uint8_t buf[8 + EVD_LINK_MAX_PAYLOAD];
  buf[0] = (uint8_t)(pkt.captured_ms & 0xFF);
  buf[1] = (uint8_t)((pkt.captured_ms >> 8) & 0xFF);
  buf[2] = (uint8_t)((pkt.captured_ms >> 16) & 0xFF);
  buf[3] = (uint8_t)((pkt.captured_ms >> 24) & 0xFF);
  const uint32_t idx = g_cdrFramesSent;
  buf[4] = (uint8_t)(idx & 0xFF);
  buf[5] = (uint8_t)((idx >> 8) & 0xFF);
  buf[6] = (uint8_t)((idx >> 16) & 0xFF);
  buf[7] = (uint8_t)((idx >> 24) & 0xFF);
  const int n = pkt.len > 0 ? pkt.len : 0;
  if (n > (int)(EVD_LINK_MAX_PAYLOAD - 8)) return;
  memcpy(buf + 8, pkt.data, (size_t)n);
  // [audio-copies] The duplicate send existed only to paper over the faulty
  // CDR->CTR wire. The soldered J3 harness measures ~0.2 % per-copy CRC, and a
  // single loss now shows up as a real sequence gap for the player to conceal
  // (that is what the frame index in the payload is for). One copy cuts the
  // link load by two thirds.
  // [cdr-output-pacer] The coder used to forward each encoded frame the moment
  // it was produced, so a burst of I2S chunks became a burst on the link. With
  // a 44.1 kHz source the resampler smoothed that; with a TV at 48 kHz
  // (passthrough) it did not, and the transport board's queue turned the bursts
  // into a permanent 240 ms delay (2026-12-05). Pace here - after every early
  // return, so an OTA transfer is never delayed by it - so the wire sees one
  // frame per period even when two chunks land together.
  {
    static uint32_t lastSendMs = 0;
    const uint32_t nowMs = millis();
    if (lastSendMs != 0) {
      const uint32_t sinceMs = nowMs - lastSendMs;
      if (sinceMs < (uint32_t)OPUS_FRAME_MS) {
        vTaskDelay(pdMS_TO_TICKS((uint32_t)OPUS_FRAME_MS - sinceMs));
      }
    }
    lastSendMs = millis();
  }

  bool sent = false;
  for (int i = 0; i < EVD_AUDIO_COPIES; i++) {
    if (evdLinkSend(EVD_LINK_T_AUDIO, buf, (uint16_t)(n + 8))) sent = true;
  }
  if (sent) {
    g_cdrFramesSent++;
    g_cdrStreaming = true;
  }

  // [audio-copy-delayed] Back-to-back copies die together in a burst: the
  // 17:01 recording shows 23 corrupted frames in 60 s arriving in clumps, which
  // an adjacent duplicate cannot survive. This copy lands 2 frames (40 ms)
  // later, so a burst has to span 40 ms to take both. Safe only because the
  // transport board now keeps an 8-deep seen-window: a late copy of a frame it
  // already forwarded is dropped, and a late copy whose original was lost gets
  // through.
  #define EVD_DELAY_COPY_FRAMES 2
  #define EVD_DELAY_RING        4
  static uint8_t  g_delayBuf[EVD_DELAY_RING][8 + EVD_LINK_MAX_PAYLOAD];
  static uint16_t g_delayLen[EVD_DELAY_RING];
  static uint8_t  g_delayWait[EVD_DELAY_RING];
  static uint8_t  g_delaySlot = 0;

  for (int i = 0; i < EVD_DELAY_RING; i++) {
    if (g_delayWait[i] == 0) continue;
    if (--g_delayWait[i] == 0) {
      evdLinkSend(EVD_LINK_T_AUDIO, g_delayBuf[i], g_delayLen[i]);
    }
  }
  if (sent && n + 8 <= (int)sizeof(g_delayBuf[0])) {
    memcpy(g_delayBuf[g_delaySlot], buf, (size_t)(n + 8));
    g_delayLen[g_delaySlot]  = (uint16_t)(n + 8);
    g_delayWait[g_delaySlot] = EVD_DELAY_COPY_FRAMES;
    g_delaySlot = (uint8_t)((g_delaySlot + 1) % EVD_DELAY_RING);
  }
}

// ============================================================================
//  Link: control in (JSON from the CTR)
// ============================================================================
// Deliberately tiny: the CDR is not a JSON database, it applies six numbers and
// two strings. Anything unknown is ignored, so a newer CTR stays compatible.
static int cdrJsonInt(const char *js, const char *key, int dflt) {
  char pat[24];
  snprintf(pat, sizeof(pat), "\"%s\":", key);
  const char *p = strstr(js, pat);
  if (!p) return dflt;
  p += strlen(pat);
  while (*p == ' ') ++p;
  return atoi(p);
}

static bool cdrJsonStr(const char *js, const char *key, char *out, size_t n) {
  char pat[24];
  snprintf(pat, sizeof(pat), "\"%s\":\"", key);
  const char *p = strstr(js, pat);
  if (!p) return false;
  p += strlen(pat);
  size_t i = 0;
  while (*p && *p != '"' && i + 1 < n) out[i++] = *p++;
  out[i] = 0;
  return true;
}

inline void cdrApplyControl(const char *js) {
  // Encoder settings. Ranges are clamped here as well as on the CTR: a
  // corrupted frame must never reach opus_encoder_ctl() with a bad value.
  int v;
  if ((v = cdrJsonInt(js, "mv", -1)) >= 0) masterVolume = (uint8_t)constrain(v, 0, 100);
  if ((v = cdrJsonInt(js, "cx", -1)) >= 0) g_pendingComplexity = constrain(v, 0, 10);
  if ((v = cdrJsonInt(js, "br", -1)) > 0) {
    g_newBitrate = (int32_t)constrain(v, 6000, 192000);
  }
  if ((v = cdrJsonInt(js, "vb", -1)) >= 0) g_newVbr = v ? 1 : 0;
  if ((v = cdrJsonInt(js, "vc", -1)) >= 0) g_newVbrConstraint = v ? 1 : 0;
  // [src-switch-cdr] The CTR owns source selection; mirror it so this board
  // reads I2S (BT/AUX), its own USB device, or the link PCM accordingly.
  if ((v = cdrJsonInt(js, "src", -1)) >= 0) {
    if (v >= 0 && v <= 2) serverInputSource = (ServerInputSource)v;
  }
  if ((v = cdrJsonInt(js, "qm", -1)) >= 0) {
    const bool want = v != 0;
    if (want != quietModeEnabled) {
      quietModeEnabled = want;
      g_quietFiltersNeedReconfig = true;
    }
  }
  if ((v = cdrJsonInt(js, "sr", -1)) > 0) {
    if (v == OPUS_SAMPLE_RATE_48K || v == OPUS_SAMPLE_RATE_24K) {
      if ((uint32_t)v != g_opusSampleRate && g_pendingOpusSampleRate != 0xFFFFFFFF)
        g_pendingOpusSampleRate = (uint32_t)v;
    }
  }
  char s[16];
  if (cdrJsonStr(js, "sg", s, sizeof(s))) {
    if      (!strcmp(s, "music")) g_newSignal = OPUS_SIGNAL_MUSIC;
    else if (!strcmp(s, "voice")) g_newSignal = OPUS_SIGNAL_VOICE;
    else if (!strcmp(s, "auto"))  g_newSignal = OPUS_AUTO;
  }
  if (cdrJsonStr(js, "ap", s, sizeof(s))) {
    if      (!strcmp(s, "audio"))    g_newApplication = OPUS_APPLICATION_AUDIO;
    else if (!strcmp(s, "voip"))     g_newApplication = OPUS_APPLICATION_VOIP;
    else if (!strcmp(s, "lowdelay")) g_newApplication = OPUS_APPLICATION_RESTRICTED_LOWDELAY;
  }
  g_encoderSettingsDirty = true;
  g_cdrCtrlFrames++;

  // [ctrl-change-log] One line only when the received settings actually
  // differ from the last frame, so a 1 Hz heartbeat does not flood the log
  // but every operator change is visible on the console.
  {
    static uint32_t lastFp = 0;
    const int cxNow = (g_pendingComplexity >= 0) ? (int)g_pendingComplexity
                                                 : (int)currentOpusComplexity;
    const uint32_t fp = ((uint32_t)masterVolume << 24) ^
                        ((uint32_t)(cxNow & 0xF) << 20) ^
                        ((uint32_t)((g_newBitrate / 1000) & 0x1FF) << 8) ^
                        ((uint32_t)(g_opusSampleRate / 1000)) ^
                        (quietModeEnabled ? 8u : 0u) ^
                        (gEq.enabled ? 4u : 0u) ^
                        ((uint32_t)(g_newSignal & 0x3) << 2) ^
                        ((uint32_t)(g_newApplication & 0x3));
    if (fp != lastFp) {
      lastFp = fp;
      LOGI("[CTRL] vol=%u cx=%d br=%ld vb=%d vc=%d sr=%u sig=%d app=%d "
           "quiet=%d eq=%d",
           (unsigned)masterVolume, cxNow, (long)g_newBitrate,
           (int)g_newVbr, (int)g_newVbrConstraint, (unsigned)g_opusSampleRate,
           (int)g_newSignal, (int)g_newApplication,
           quietModeEnabled ? 1 : 0, gEq.enabled ? 1 : 0);
    }
  }

  // EQ: { "qe":1, "g":[0,0,...] } - ten dB values x10 (i.e. 45 = +4.5 dB).
  if ((v = cdrJsonInt(js, "qe", -1)) >= 0) gEq.enabled = (v != 0);
  const char *g = strstr(js, "\"g\":[");
  if (g) {
    g += 5;
    for (int b = 0; b < EQ_BAND_COUNT; ++b) {
      while (*g == ' ') ++g;
      if (*g == ']' || *g == 0) break;
      const float db10 = (float)atof(g);
      gEq.gains[b] = db10 / 10.0f;
      while (*g && *g != ',' && *g != ']') ++g;
      if (*g == ',') ++g;
    }
    gEq.dirty = true;   // rebuilt by the audio task on the next frame
  }
}

// ============================================================================
//  Link: PCM in (DLNA / USB from the CTR)
//
//  The CTR forwards 48 kHz stereo PCM for the sources it owns. Those chunks are
//  already at the encoder rate, so they bypass the I2S rate estimator and go
//  straight into a dedicated queue that audioProcessingTask() also drains.
// ============================================================================
inline void cdrApplyPcm(const uint8_t *payload, uint16_t len) {
  if (len <= 4 || !linkPcmQueue) return;
  RawChunk rc;
  const uint32_t room = len - 4;
  if (room > sizeof(rc.data)) return;
  rc.captured_ms = (uint32_t)payload[0] | ((uint32_t)payload[1] << 8) |
                   ((uint32_t)payload[2] << 16) | ((uint32_t)payload[3] << 24);
  memcpy(rc.data, payload + 4, room);
  rc.len = room;
  if (xQueueSend(linkPcmQueue, &rc, 0) != pdTRUE) statRawDropped++;
}

inline void cdrLinkRx(uint8_t type, const uint8_t *payload, uint16_t len, uint32_t) {
  if (type == EVD_LINK_T_CTRL) {
    char js[EVD_LINK_MAX_PAYLOAD + 1];
    const uint16_t n = len < EVD_LINK_MAX_PAYLOAD ? len : EVD_LINK_MAX_PAYLOAD;
    memcpy(js, payload, n);
    js[n] = 0;
    cdrApplyControl(js);
  } else if (type == EVD_LINK_T_PCM) {
    cdrApplyPcm(payload, len);
  } else if (type == EVD_LINK_T_FW) {
    // [link-fw-ota] payload[0] is the sub-type, the rest belongs to it.
    if (len >= 1) cdrFwHandle(payload[0], payload + 1, (uint16_t)(len - 1));
  }
}

// ============================================================================
//  Status out (1 Hz)
// ============================================================================
inline void cdrPublishStatus() {
  const uint32_t hTot  = (uint32_t)ESP.getHeapSize();
  const uint32_t hFree = (uint32_t)ESP.getFreeHeap();
  const int      heapUsedPct =
      hTot ? (int)(100 - ((uint64_t)hFree * 100ULL / hTot)) : -1;
  char js[440];   // [psram-pct] room for the PSRAM percentage
  snprintf(js, sizeof(js),
           "{\"sr\":%u,\"inHz\":%.1f,\"us\":%u,\"drop\":%u,\"pot\":%u,\"mv\":%u,"
           "\"cx\":%d,\"br\":%ld,\"vb\":%d,\"vc\":%d,\"qm\":%d,\"qe\":%d,"
           "\"frames\":%lu,\"up\":%lu,"
           "\"c0\":%d,\"c1\":%d,\"hp\":%d,\"h\":%u,\"pf\":%u,"
           "\"rc\":%lu,\"lv\":%d,\"usb\":%d,\"pp\":%d}",
           (unsigned)g_opusSampleRate,
           (double)smoothedInputRate,
           (unsigned)gAvgEncodeUs,
           (unsigned)statOpusDropped,
           (unsigned)potVolume,
           (unsigned)masterVolume,
           (int)currentOpusComplexity,
           (long)g_newBitrate,
           (int)g_newVbr,
           (int)g_newVbrConstraint,
           quietModeEnabled ? 1 : 0,
           gEq.enabled ? 1 : 0,
           (unsigned long)g_cdrFramesSent,
           (unsigned long)millis(),
           (int)g_cdrCpu0, (int)g_cdrCpu1,
           (int)heapUsedPct, (unsigned)ESP.getFreeHeap(),
           (unsigned)ESP.getFreePsram(),
           (unsigned long)g_evdLink.rxCTRL, (int)EVD_LINK_VERSION,
           // [usb-state] Is the UAC speaker actually running? The CTR shows
           // "USB not connected" in the Source panel instead of silence with
           // no explanation when the host is not plugged into this board.
           (int)(usbSpeakerReady() ? 1 : 0),
           // [psram-pct] 8 MB PSRAM is essentially unused; show it so the
           // dashboard stops implying that internal heap % is "the RAM".
           (int)((ESP.getPsramSize() > 0)
                   ? (100 - (int)((uint64_t)ESP.getFreePsram() * 100ULL / ESP.getPsramSize()))
                   : -1));
  evdLinkSendText(EVD_LINK_T_STATUS, js);
}

// ============================================================================
//  CPU sampling for the 1 Hz STATUS frame
//
//  Same method as EVDSTS.h on the transport board: delta the per-core idle
//  task's runtime against pulTotalRunTime (which is wall clock on ESP-IDF,
//  not a sum of task runtimes), then busy% = 100 - idle%. uint32 subtraction
//  is wrap-safe. The CDR has ~12 tasks, so 32 slots is ample.
// ============================================================================
inline void cdrSampleCpu() {
  static TaskStatus_t snap[32];
  static uint32_t prevIdle0 = 0, prevIdle1 = 0, prevTot = 0;
  static bool     haveBase  = false;

  uint32_t total = 0;
  UBaseType_t n = uxTaskGetSystemState(snap, 32, &total);
  if (n == 0 || total == 0) return;
  if (n > 32) n = 32;

  TaskHandle_t i0h = xTaskGetIdleTaskHandleForCore(0);
  TaskHandle_t i1h = xTaskGetIdleTaskHandleForCore(1);
  uint32_t i0 = 0, i1 = 0;
  bool f0 = false, f1 = false;
  for (UBaseType_t i = 0; i < n; i++) {
    if (snap[i].xHandle == i0h) { i0 = snap[i].ulRunTimeCounter; f0 = true; }
    if (snap[i].xHandle == i1h) { i1 = snap[i].ulRunTimeCounter; f1 = true; }
  }
  if (i0h == i1h) { i1 = i0; f1 = f0; }        // unicore build
  if (!f0 || !f1) return;                       // hold last value

  if (!haveBase) {
    prevIdle0 = i0; prevIdle1 = i1; prevTot = total; haveBase = true;
    return;
  }
  const uint32_t dTot = total - prevTot;
  if (dTot < 100000u || dTot >= 0x80000000u) {   // <100 ms or absurd window
    prevIdle0 = i0; prevIdle1 = i1; prevTot = total;
    return;
  }
  const uint32_t dI0 = i0 - prevIdle0;
  const uint32_t dI1 = i1 - prevIdle1;
  if (dI0 <= dTot && dI1 <= dTot) {
    const int p0 = 100 - (int)((uint64_t)dI0 * 100ULL / dTot);
    const int p1 = 100 - (int)((uint64_t)dI1 * 100ULL / dTot);
    g_cdrCpu0 = (int8_t)constrain(p0, 0, 100);
    g_cdrCpu1 = (int8_t)constrain(p1, 0, 100);
  }
  prevIdle0 = i0; prevIdle1 = i1; prevTot = total;
}

// ============================================================================
//  Diagnostics (level 3): one compact line every 5 s, same idea as the
//  merged server's periodic dump - enough to tell encoder, link, pot and
//  queue problems apart from the serial console alone.
// ============================================================================
inline void cdrLogStats() {
  const uint32_t qRaw = rawQueue     ? uxQueueMessagesWaiting(rawQueue)     : 0;
  const uint32_t qEnc = encodeQueue  ? uxQueueMessagesWaiting(encodeQueue)  : 0;
  const uint32_t qPcm = linkPcmQueue ? uxQueueMessagesWaiting(linkPcmQueue) : 0;
#if POT_ENABLED
  char potTxt[56];
  snprintf(potTxt, sizeof(potTxt), "raw=%u %umV pos=%u%% vol=%u%%",
           (unsigned)g_potRaw, (unsigned)g_potMv,
           (unsigned)g_potPctLive, (unsigned)potVolume);
#else
  char potTxt[56];
  snprintf(potTxt, sizeof(potTxt), "off vol=%u%%", (unsigned)potVolume);
#endif
  char line[256];
  snprintf(line, sizeof(line),
       "[STAT] t=%lus | in=%.0fHz enc=%uHz %ldbps cx=%d | enc=%lu drop=%lu "
       "us=%lu/pk%lu ovr=%lu | q raw=%lu enc=%lu pcm=%lu | link txf=%lu "
       "txd=%lu rxc=%lu crc=%lu rsy=%lu | pot %s master=%u%% | quiet=%d eq=%d "
       "| c0=%d c1=%d heap=%lu hp=%d%% stackHwm=%u",
       (unsigned long)(millis() / 1000),
       (double)smoothedInputRate,
       (unsigned)g_opusSampleRate,
       (long)g_newBitrate,
       (int)currentOpusComplexity,
       (unsigned long)statOpusEncoded,
       (unsigned long)statOpusDropped,
       (unsigned long)gAvgEncodeUs,
       (unsigned long)statEncodePeakUsLastSec,
       (unsigned long)statEncodeOverrunsTotal,
       (unsigned long)qRaw, (unsigned long)qEnc, (unsigned long)qPcm,
       (unsigned long)g_evdLink.txFrames,
       (unsigned long)g_evdLink.txDrops,
       (unsigned long)g_evdLink.rxCTRL,
       (unsigned long)g_evdLink.rxCrc,
       (unsigned long)g_evdLink.rxResync,
       potTxt, (unsigned)masterVolume,
       quietModeEnabled ? 1 : 0, gEq.enabled ? 1 : 0,
       (int)g_cdrCpu0, (int)g_cdrCpu1, (unsigned long)ESP.getFreeHeap(),
       (int)(100 - (uint64_t)ESP.getFreeHeap() * 100ULL /
             (ESP.getHeapSize() ? ESP.getHeapSize() : 1)),
       (unsigned)(g_encodeTaskHandle ? uxTaskGetStackHighWaterMark(g_encodeTaskHandle) : 0));
  // [stat-line-not-in-ring] EVD_LOG_LINE_MAX is 128 bytes, which truncates
  // this line mid-way. The CDR has no dashboard to read the ring from, so
  // print it directly with the same wire prefix.
  if (gSerialLogLevel >= 3) {
    Serial.printf("[INFO ] %8lu ms | %s\n", (unsigned long)millis(), line);
  }
}

// ============================================================================
//  Setup / loop
// ============================================================================
void setup() {
  Serial.begin(LOG_BAUD);
  delay(150);
  Serial.printf("\n=== Enkelvoud CDR %s (encoder board) ===\n", FW_VERSION);

  // No WiFi, no web server, no NVS: the CTR owns every persisted setting.
  createSyncPrimitives();

  pinMode(pinLinkReady, OUTPUT);
  digitalWrite(pinLinkReady, LOW);
#if POT_ENABLED
  pinMode(pinVolumePot, INPUT);
  // [pot-adc-explicit] The merged firmware relied on the core defaults. Pin
  // them so a core upgrade cannot silently change the range, and log the
  // setup so a wrong reading can be told apart from a wrong wiring.
  analogReadResolution(12);
  analogSetPinAttenuation(pinVolumePot, ADC_11db);
  LOGI("pot: GPIO%d 12-bit, ADC_11db%s", pinVolumePot,
       POT_ADC_INVERT ? " (inverted)" : "");
#else
  potVolume = 100;
  LOGI("pot: DISABLED (POT_ENABLED=0) - gain fixed at 100%%, "
       "dashboard master volume is the only control");
#endif

  // Encoder defaults, replaced within one second by the CTR's CTRL frame.
  masterVolume         = 100;
  potVolume            = 100;
  masterMuted          = false;
  quietModeEnabled     = false;
  g_opusSampleRate     = OPUS_SAMPLE_RATE_DEFAULT;
  g_opusFrameSamples   = OPUS_SAMPLE_RATE_DEFAULT / (1000 / OPUS_FRAME_MS);
  g_pendingComplexity  = 4;
  g_newBitrate         = OPUS_BITRATE;
  g_newVbr             = 1;
  g_newVbrConstraint   = 1;
  g_newSignal          = OPUS_SIGNAL_MUSIC;
  g_newApplication     = OPUS_APPLICATION_AUDIO;
  serverInputSource    = SRC_FROM_I2S;

  // [cdr-link-first] Bring the link up before the audio tasks: a CTR that is
  // already running gets its CTRL frame in, and the first encoded frames have
  // somewhere to go.
  // [usb-on-cdr] Bring the UAC device up on core 0 with the rest of the
  // coder board's non-Opus work. Failure is not fatal: BT/I2S keeps working.
  initUsbLifecycle();
  if (startServerUsbAudio()) LOGI("USB audio device started (host playback)");
  else LOGW("USB audio device unavailable: %s", usbLastError());

  cdrFwInit();                 // OTA writer task (firmware arrives over the link)
  if (!evdLinkBegin(pinLinkRx, pinLinkTx, cdrLinkRx, 6, 5)) {
    LOGE("link: begin failed (no TX queue / task)");
  } else {
    LOGI("link: %d baud, RX=%d TX=%d READY=%d", EVD_LINK_BAUD,
       pinLinkRx, pinLinkTx, pinLinkReady);
  }

  // Queues: rawQueue (I2S producer), encodeQueue (proc -> encode), plus the
  // link PCM queue. opusQueue is NOT created here: encoded frames leave over
  // the link instead of a local UDP pacer.
  rawQueue     = xQueueCreate(RAW_QUEUE_LEN, sizeof(RawChunk));
  encodeQueue  = xQueueCreate(ENCODE_QUEUE_LEN, sizeof(EncodeFrame));
  linkPcmQueue = xQueueCreate(4, sizeof(RawChunk));
  if (!rawQueue || !encodeQueue || !linkPcmQueue) {
    LOGE("queue create failed (heap %u)", (unsigned)ESP.getFreeHeap());
  }

  setup_opus(g_opusSampleRate);
  configureQuietFilters();
  eqInit();
  setup_i2s_in();

  xTaskCreatePinnedToCore(audioReadTask,       "audioRead",  4096,  nullptr, 6, nullptr, 0);
  xTaskCreatePinnedToCore(audioProcessingTask, "audioProc",  8192,  nullptr, 2, nullptr, 0);

  // [cdr-encode-stack-pinned] Same trap the merged firmware documents in
  // [encode-stack-pinned]: the ESP-IDF port allocates task stacks with
  // MALLOC_CAP_SPIRAM, so a plain create puts the 24 KB encoder stack in
  // PSRAM. libopus uses alloca heavily and overran it - "Stack canary
  // watchpoint triggered (audioEncode)" the instant the first real frame was
  // encoded, then a reboot loop. The stack must come from INTERNAL DRAM and
  // be handed to xTaskCreateStaticPinnedToCore().
  {
    // [cdr-encode-stack-units] xTaskCreateStaticPinnedToCore() takes the
    // stack depth in StackType_t WORDS, while heap_caps_malloc() takes BYTES.
    // Passing ENCODE_STACK_BYTES (bytes) as the depth - which is what the
    // merged firmware does - makes FreeRTOS believe the stack is 4x larger
    // than the buffer it was given: the task's stack grows from beyond the
    // end of the allocation and its start-of-stack canary sits in heap memory
    // that the allocator later reuses. That is the "Stack canary watchpoint
    // triggered (audioEncode)" reboot loop. Allocate the exact byte count for
    // the requested depth.
    // [cdr-encode-stack-size] libopus is built with USE_ALLOCA (see the
    // library's config.h): every encode frame alloca()s its CELT working
    // buffers on this task's stack, so 24-32 KB is marginal and overflowed
    // inside run_prefilter on the first real frame. 64 KB internal leaves
    // room for the alloca chain; the [STAT] line reports the high-water mark
    // so it can be trimmed with evidence instead of guesswork.
    static const size_t kEncStackBytes = 65536;          // 64 KB, real bytes
    // [enc-stack-placement] 1 = PSRAM, 0 = internal DRAM. Internal is the
    // proven configuration (a PSRAM stack is not canary-checked by the port,
    // and libopus overran it at 24-32 KB). Left switchable so the cost of
    // PSRAM can be measured rather than guessed: PSRAM reads are ~4x slower,
    // so this is the experiment, not the default.
// Measured 2026-11-29 (48 kHz stereo, 192 kbps, complexity 4):
//   INTERNAL DRAM : encode 8.1 ms/frame, core 1 ~41 %
//   PSRAM         : encode 9.5 ms/frame, core 1 ~48 %   (stable, no overflow)
// PSRAM costs ~16 % of encode time, so internal stays the default. Set to 1
// to trade speed for ~64 KB of internal DRAM.
#ifndef CDR_ENC_STACK_PSRAM
#define CDR_ENC_STACK_PSRAM 0
#endif
    static StaticTask_t s_encodeTcb;
    static StackType_t *s_encodeStack = nullptr;
    if (s_encodeStack == nullptr) {
      const uint32_t caps = CDR_ENC_STACK_PSRAM
                              ? (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
                              : (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
      s_encodeStack = (StackType_t *)heap_caps_malloc(kEncStackBytes, caps);
      LOGW("encode stack: %u B from %s", (unsigned)kEncStackBytes,
           CDR_ENC_STACK_PSRAM ? "PSRAM" : "INTERNAL DRAM");
    }
    if (s_encodeStack != nullptr) {
      TaskHandle_t h = xTaskCreateStaticPinnedToCore(
          audioEncodeTask, "audioEncode",
          kEncStackBytes / sizeof(StackType_t), nullptr, 5,
          s_encodeStack, &s_encodeTcb, 1);
      g_encodeTaskHandle = h;
      if (h == nullptr) {
        LOGE("FAILED to create audioEncodeTask (static)");
      } else {
        LOGI("audioEncode task: %u B stack from INTERNAL DRAM (static, %u units)",
             (unsigned)kEncStackBytes, (unsigned)(kEncStackBytes / sizeof(StackType_t)));
      }
    } else {
      LOGE("audioEncode: internal DRAM unavailable; falling back to a "
           "PSRAM-eligible stack (expect canary faults)");
      xTaskCreatePinnedToCore(audioEncodeTask, "audioEncode", ENCODE_STACK_BYTES,
                              nullptr, 5, nullptr, 1);
    }
  }

  LOGI("Pins: BT BCLK=%d LRC=%d DIN=%d | pot=%d | link RX=%d TX=%d READY=%d",
       pinBtBclk, pinBtLrc, pinBtDin, pinVolumePot,
       pinLinkRx, pinLinkTx, pinLinkReady);
  LOGI("CDR ready: heap %u, PSRAM %u, cores %d",
       (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram(),
       (int)ESP.getChipCores());
}

void loop() {
#if POT_ENABLED
  serviceVolumePot();
#endif

  static uint32_t lastStatsMs = 0;
  const uint32_t nowStats = millis();
  if (nowStats - lastStatsMs >= 5000) {
    lastStatsMs = nowStats;
    cdrLogStats();
  }

  const uint32_t now = millis();
  if (now - g_cdrLastStatusMs >= 1000) {
    g_cdrLastStatusMs = now;
    cdrSampleCpu();
    cdrPublishStatus();
  }
  // [link-ready-beacon] Driven on EVERY loop (~2 ms), not inside the 1 Hz
  // block above. Inside that block (now/500)&1 was sampled once per ~1000 ms,
  // so it kept the same parity and the pin never changed: the CTR counted
  // zero edges and concluded the READY wire was missing even when it was
  // connected.
  digitalWrite(pinLinkReady, ((millis() / 500) & 1u) ? HIGH : LOW);
  delay(2);
}


