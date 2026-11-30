#pragma once
// ============================================================================
//  EVDLink.h - framed UART link between EVDCDR (encoder) and EVDCTR (transport)
//
//  The split puts the PCM/Opus engine on the CDR board and everything with a
//  network stack on the CTR board. This header is the only thing they share at
//  runtime: one full-duplex UART, framed, CRC-checked, with a TX queue so no
//  audio task ever blocks on a 3 Mbaud write.
//
//  ---- Frame layout (little endian) -----------------------------------------
//
//      A5 5A | ver(1) | type(1) | len(2) | seq(4) | payload(len) | crc16(2)
//      \_______/ \_________________________________________/   \_______/
//        magic            covered by CRC-16/CCITT-FALSE          CRC
//
//  CRC is computed over ver..payload (magic excluded) so a stray A5 5A in the
//  stream cannot look like a frame start.
//
//  ---- Traffic --------------------------------------------------------------
//
//      CDR -> CTR   AUDIO   captured_ms(4) + Opus bytes      (50 / s)
//                   STATUS  JSON telemetry                    (1 / s)
//      CTR -> CDR   CTRL    JSON settings                      (on change + 1 / s)
//                   PCM     captured_ms(4) + int16 stereo     (DLNA / USB only)
//
//  ---- Why UART -------------------------------------------------------------
//
//  The audio payload is tiny (<= 1 kB per 20 ms frame) and the CTR->CDR PCM
//  path is the only bulk traffic (192 kB/s at 48 kHz stereo). 3 Mbaud 8N1
//  carries 300 kB/s, which leaves ~35 % headroom. Two wires plus ground, no
//  clock skew, and the S3's UART has an 8 KB DMA-backed RX FIFO per port.
//
//  ---- Threading ------------------------------------------------------------
//
//  Producers (audio encoder on CDR, PCM link task on CTR) only ever push into
//  the TX queue: a 1 kB frame takes 3.4 ms on the wire and must never run on
//  the encode path. One TX task owns the port; one RX task owns the parser.
//  Both sides are safe to call from any task.
// ============================================================================
#include <Arduino.h>
#include <driver/uart.h>

// [link-idf-uart] One physical port, configured explicitly.
#ifndef EVD_LINK_UART
#define EVD_LINK_UART UART_NUM_1
#endif

// [link-core] Which core owns the link tasks. Defaults to core 1 (the "work"
// core on the transport board); the coder board overrides it before including
// this header so its link tasks sit on core 0 with the rest of its non-Opus
// work.
#ifndef EVD_LINK_CORE
#define EVD_LINK_CORE 1
#endif
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <string.h>
#include <stdio.h>

// [link-pins-are-arguments] The pins are passed to evdLinkBegin() by the
// sketch; this header deliberately defines NO pin macros. It used to carry
// "#ifndef pinLinkTx / #define pinLinkTx 17" fallbacks, which silently
// rewrote the CDR's "static const int pinLinkTx = 5" to 17 for every use
// after the include - the coder board then drove its link on top of the I2S
// clock/data pins. A const int is not a macro, so #ifndef cannot see it.

// [link-baud-2m] 3 Mbaud left no margin on this harness: the CDR->CTR wire
// showed ~2.5 corrupted frames/s (5 %) while the other direction was clean.
// 2 Mbaud still carries 250 KB/s, enough for 48 kHz stereo PCM forwarding
// (~205 KB/s with framing) and far more than the Opus stream needs (~25 KB/s).
#define EVD_LINK_BAUD         2000000
#define EVD_LINK_MAGIC0       0xA5
#define EVD_LINK_MAGIC1       0x5A
#define EVD_LINK_VERSION      1

#define EVD_LINK_T_AUDIO      0x01
#define EVD_LINK_T_STATUS     0x02
#define EVD_LINK_T_CTRL       0x03
#define EVD_LINK_T_PCM        0x04
// [link-fw-ota] Firmware transfer to the coder board. It has no network of
// its own, so its OTA image travels over this link. payload[0] is the
// sub-type; the rest is sub-type specific.
#define EVD_LINK_T_FW         0x06
#define EVD_FW_SUB_BEGIN      0x01   // u32 size, u16 crc16(payload 6)
#define EVD_FW_SUB_DATA       0x02   // u32 offset, then bytes
#define EVD_FW_SUB_END        0x03   // u16 crc16
#define EVD_FW_SUB_ACK        0x04   // u32 ackedOffset, u8 status
#define EVD_FW_CHUNK          500    // bytes per DATA frame
#define EVD_FW_STATUS_OK      0
#define EVD_FW_STATUS_ERROR   1

#define EVD_LINK_HDR_BYTES    10
#define EVD_LINK_CRC_BYTES    2
// Opus 1024 + 4, or one I2S_READ_CHUNK_BYTES (1024) + 4. 1088 keeps the queue
// slots aligned and leaves room for a future 1280-byte PCM chunk.
#define EVD_LINK_MAX_PAYLOAD  1088
// [link-txq-depth] 6 frames was too shallow once audio was sent three times:
// the queue stayed full, so control frames (OTA acks) were silently dropped
// with xQueueSend(...,0) and the sender waited for an ack that never left.
#define EVD_LINK_TXQ_DEPTH    16
//
//  [link-header-sync] This file is byte-identical in EVDCDR/ and EVDCTR/.
//  The frame layout is the contract between two independently flashed boards:
//  any edit must be copied to the other folder and both reflashed together,
//  otherwise the link resyncs forever (rxResync climbs, no audio).

// ---- CRC-16/CCITT-FALSE ----------------------------------------------------
inline uint16_t evdLinkCrc16(const uint8_t *d, size_t n) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < n; ++i) {
    crc ^= (uint16_t)((uint16_t)d[i] << 8);
    for (int b = 0; b < 8; ++b) {
      crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021)
                           : (uint16_t)(crc << 1);
    }
  }
  return crc;
}

struct LinkFrame {
  uint8_t  type;
  uint16_t len;
  uint32_t seq;
  uint8_t  payload[EVD_LINK_MAX_PAYLOAD];
};

// RX dispatch: called from the link RX task with a validated frame.
typedef void (*EvdLinkRxHandler)(uint8_t type, const uint8_t *payload,
                                 uint16_t len, uint32_t seq);

struct EvdLinkState {
  QueueHandle_t      txq      = nullptr;
  EvdLinkRxHandler   handler  = nullptr;
  volatile uint32_t  txFrames = 0;
  volatile uint32_t  txDrops  = 0;
  volatile uint32_t  rxFrames = 0;
  volatile uint32_t  rxCrc    = 0;
  volatile uint32_t  rxResync = 0;
  volatile uint32_t  rxAUDIO  = 0;
  volatile uint32_t  rxSTATUS = 0;
  volatile uint32_t  rxCTRL   = 0;
  volatile uint32_t  rxPCM    = 0;
  volatile uint32_t  rxFW     = 0;
  // [link-rx-diagnostics] rxBytes counts every byte the port delivered, so a
  // report can tell "nothing is wired" (0) from "noise on the line" (>0 but
  // no valid frames). rxFlushes counts flood-guard drains.
  volatile uint32_t  rxBytes  = 0;
  volatile uint32_t  rxFlushes = 0;
  volatile uint32_t  lastRxMs = 0;
  uint32_t           txSeq    = 0;
  uint32_t           rxSeq    = 0;
  uint32_t           bytesSinceFrame = 0;
  uint32_t           lastValidMs     = 0;
  bool               started  = false;
};

// static, not inline: the sketch is a single translation unit, and this
// keeps the header valid on toolchains without C++17 inline variables.
static EvdLinkState g_evdLink;

// ----------------------------------------------------------------------------
//  TX
// ----------------------------------------------------------------------------
inline bool evdLinkSend(uint8_t type, const uint8_t *payload, uint16_t len) {
  if (!g_evdLink.started || !g_evdLink.txq) return false;
  if (len > EVD_LINK_MAX_PAYLOAD) { g_evdLink.txDrops++; return false; }
  LinkFrame f;
  f.type = type;
  f.len  = len;
  f.seq  = g_evdLink.txSeq++;
  if (len) memcpy(f.payload, payload, len);
  // Never block: a full queue means the far side stopped draining, and
  // dropping the newest frame is exactly what the audio path wants.
  if (xQueueSend(g_evdLink.txq, &f, 0) != pdTRUE) {
    g_evdLink.txDrops++;
    return false;
  }
  return true;
}

inline bool evdLinkSendText(uint8_t type, const char *text) {
  size_t n = text ? strlen(text) : 0;
  if (n > EVD_LINK_MAX_PAYLOAD) n = EVD_LINK_MAX_PAYLOAD;
  return evdLinkSend(type, (const uint8_t *)text, (uint16_t)n);
}

inline void evdLinkTxTask(void *) {
  LinkFrame f;
  uint8_t out[EVD_LINK_HDR_BYTES + EVD_LINK_MAX_PAYLOAD + EVD_LINK_CRC_BYTES];
  for (;;) {
    if (xQueueReceive(g_evdLink.txq, &f, portMAX_DELAY) != pdTRUE) continue;

    out[0] = EVD_LINK_MAGIC0;
    out[1] = EVD_LINK_MAGIC1;
    out[2] = EVD_LINK_VERSION;
    out[3] = f.type;
    out[4] = (uint8_t)(f.len & 0xFF);
    out[5] = (uint8_t)((f.len >> 8) & 0xFF);
    out[6] = (uint8_t)(f.seq & 0xFF);
    out[7] = (uint8_t)((f.seq >> 8) & 0xFF);
    out[8] = (uint8_t)((f.seq >> 16) & 0xFF);
    out[9] = (uint8_t)((f.seq >> 24) & 0xFF);
    if (f.len) memcpy(out + EVD_LINK_HDR_BYTES, f.payload, f.len);

    // CRC over ver..payload (i.e. everything after the magic).
    const uint16_t crc = evdLinkCrc16(out + 2, (size_t)(EVD_LINK_HDR_BYTES - 2) + f.len);
    const size_t total = EVD_LINK_HDR_BYTES + f.len + EVD_LINK_CRC_BYTES;
    out[total - 2] = (uint8_t)(crc & 0xFF);
    out[total - 1] = (uint8_t)((crc >> 8) & 0xFF);

    uart_write_bytes(EVD_LINK_UART, out, total);
    g_evdLink.txFrames++;
  }
}

// ----------------------------------------------------------------------------
//  RX
// ----------------------------------------------------------------------------
inline int evdLinkAvailable() {
  size_t n = 0;
  uart_get_buffered_data_len(EVD_LINK_UART, &n);
  return (int)n;
}

inline int evdLinkReadByte() {
  uint8_t b = 0;
  return (uart_read_bytes(EVD_LINK_UART, &b, 1, 0) == 1) ? (int)b : -1;
}

inline bool evdLinkReadExact(uint8_t *dst, size_t n) {
  size_t got = 0;
  uint32_t start = millis();
  while (got < n) {
    const int r = uart_read_bytes(EVD_LINK_UART, dst + got, n - got,
                                  pdMS_TO_TICKS(5));
    if (r > 0) {
      got += (size_t)r;
      // [link-rxbytes-all] Count frame payload too. Previously only the
      // magic-hunting bytes were counted, so rxBytes reported a few dozen
      // bytes while thousands flowed, and the report's noise ratio
      // (strayBytes / rxBytes) came out around 90 % on a clean link.
      g_evdLink.rxBytes += (uint32_t)r;
      start = millis();
      continue;
    }
    if (millis() - start > 30) return false;   // mid-frame stall
  }
  return true;
}

inline void evdLinkRxTask(void *) {
  uint8_t hdr[EVD_LINK_HDR_BYTES];
  uint8_t payload[EVD_LINK_MAX_PAYLOAD];
  uint8_t crcbuf[EVD_LINK_CRC_BYTES];

  for (;;) {
    // [link-rx-flood-guard] A floating or wrongly-wired RX pin delivers a
    // continuous byte stream that never contains a frame. Without this guard
    // the task never blocks: at pri 5 on core 1 it starved linkTx and loop(),
    // pinning core 1 at 100 % with txFrames stuck at 0. After 4 kB of
    // non-frame bytes we drain the FIFO and sleep 5 ms.
    if (g_evdLink.bytesSinceFrame > 4096) {
      int b;
      while ((b = evdLinkReadByte()) >= 0) {
        g_evdLink.rxBytes++;
        g_evdLink.rxResync++;
      }
      g_evdLink.rxFlushes++;
      g_evdLink.bytesSinceFrame = 0;
      vTaskDelay(pdMS_TO_TICKS(5));
      continue;
    }

    // 1. Hunt for the magic. Any other byte is a resync, not an error.
    int b = evdLinkReadByte();
    if (b < 0) { vTaskDelay(1); continue; }
    g_evdLink.rxBytes++;
    if (b != EVD_LINK_MAGIC0) {
      g_evdLink.rxResync++;
      g_evdLink.bytesSinceFrame++;
      continue;
    }
    b = evdLinkReadByte();
    if (b < 0) { vTaskDelay(1); continue; }
    g_evdLink.rxBytes++;
    if (b != EVD_LINK_MAGIC1) {
      g_evdLink.rxResync++;
      g_evdLink.bytesSinceFrame++;
      continue;
    }

    // 2. Header (magic already consumed).
    if (!evdLinkReadExact(hdr, EVD_LINK_HDR_BYTES - 2)) {
      g_evdLink.rxResync++; g_evdLink.bytesSinceFrame += 8; continue;
    }
    if (hdr[0] != EVD_LINK_VERSION) {
      g_evdLink.rxResync++; g_evdLink.bytesSinceFrame += 8; continue;
    }

    const uint8_t  type = hdr[1];
    const uint16_t len  = (uint16_t)hdr[2] | ((uint16_t)hdr[3] << 8);
    const uint32_t seq  = (uint32_t)hdr[4] | ((uint32_t)hdr[5] << 8) |
                          ((uint32_t)hdr[6] << 16) | ((uint32_t)hdr[7] << 24);
    if (len > EVD_LINK_MAX_PAYLOAD) { g_evdLink.rxResync++; continue; }

    // 3. Payload + CRC.
    if (len && !evdLinkReadExact(payload, len)) { g_evdLink.rxResync++; continue; }
    if (!evdLinkReadExact(crcbuf, EVD_LINK_CRC_BYTES)) { g_evdLink.rxResync++; continue; }
    const uint16_t crcRx = (uint16_t)crcbuf[0] | ((uint16_t)crcbuf[1] << 8);

    uint8_t crcRegion[EVD_LINK_HDR_BYTES - 2 + EVD_LINK_MAX_PAYLOAD];
    memcpy(crcRegion, hdr, EVD_LINK_HDR_BYTES - 2);
    if (len) memcpy(crcRegion + EVD_LINK_HDR_BYTES - 2, payload, len);
    if (evdLinkCrc16(crcRegion, (size_t)(EVD_LINK_HDR_BYTES - 2) + len) != crcRx) {
      g_evdLink.rxCrc++;
      continue;
    }

    // 4. Dispatch.
    g_evdLink.rxFrames++;
    g_evdLink.bytesSinceFrame = 0;
    g_evdLink.rxSeq    = seq;
    g_evdLink.lastRxMs = millis();
    switch (type) {
      case EVD_LINK_T_AUDIO:  g_evdLink.rxAUDIO++;  break;
      case EVD_LINK_T_STATUS: g_evdLink.rxSTATUS++; break;
      case EVD_LINK_T_CTRL:   g_evdLink.rxCTRL++;   break;
      case EVD_LINK_T_PCM:    g_evdLink.rxPCM++;    break;
      case EVD_LINK_T_FW:     g_evdLink.rxFW++;     break;
      default: break;
    }
    if (g_evdLink.handler) g_evdLink.handler(type, payload, len, seq);
  }
}

// ----------------------------------------------------------------------------
//  Begin
// ----------------------------------------------------------------------------
inline bool evdLinkBegin(uint8_t rxPin, uint8_t txPin, EvdLinkRxHandler handler,
                         int txPriority, int rxPriority) {
  if (g_evdLink.started) return true;
  g_evdLink.handler = handler;
  g_evdLink.txq     = xQueueCreate(EVD_LINK_TXQ_DEPTH, sizeof(LinkFrame));
  if (!g_evdLink.txq) return false;

  // [link-idf-uart] uart_set_pin() is explicit and always applied, unlike the
  // Arduino wrapper which only honours the pins on the first open of a port.
  uart_config_t cfg = {};
  cfg.baud_rate  = EVD_LINK_BAUD;
  cfg.data_bits  = UART_DATA_8_BITS;
  cfg.parity     = UART_PARITY_DISABLE;
  cfg.stop_bits  = UART_STOP_BITS_1;
  cfg.flow_ctrl  = UART_HW_FLOWCTRL_DISABLE;
  cfg.source_clk = UART_SCLK_DEFAULT;

  uart_driver_install(EVD_LINK_UART, 8192, 4096, 0, nullptr, 0);
  uart_param_config(EVD_LINK_UART, &cfg);
  uart_set_pin(EVD_LINK_UART, txPin, rxPin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  uart_set_rx_timeout(EVD_LINK_UART, 1);
  g_evdLink.started = true;

  if (xTaskCreatePinnedToCore(evdLinkTxTask, "linkTx", 5120, nullptr,
                              txPriority, nullptr, EVD_LINK_CORE) != pdPASS) return false;
  if (xTaskCreatePinnedToCore(evdLinkRxTask, "linkRx", 8192, nullptr,
                              rxPriority, nullptr, EVD_LINK_CORE) != pdPASS) return false;
  return true;
}
