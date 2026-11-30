// ============================================================================
//  EVDFwUpd.h - firmware updates for the coder board, applied from the link
// ============================================================================
//
//  EVDCDR has no network: the CTR receives the .bin over HTTP, stores it, and
//  streams it here as EVD_LINK_T_FW frames. This side writes it into the OTA
//  partition with the Arduino Update class and reboots.
//
//  [fw-writer-task] The first version wrote flash straight from the link RX
//  handler. Update.begin() erases the whole OTA partition (seconds for a
//  1.2 MB image) and every Update.write() can block on a page erase, so the
//  RX task stopped draining the UART, the 8 KB ring overflowed, frames were
//  lost and the sender stalled with no ACK progress. Flash work now happens in
//  its own task; the link handler only copies chunks into a queue.
//
//  The image is applied only if every byte arrived, the CRC matches and
//  Update.end() succeeds; any failure answers status != 0 and leaves the
//  running image untouched.
#pragma once

#include <Update.h>

static volatile int      g_fwStatus    = -1;   // -1 idle, 0 receiving, 1 ok, 2 error
static volatile uint32_t g_fwAckOffset = 0;   // bytes WRITTEN to flash
static volatile uint32_t g_fwExpected  = 0;   // bytes ACCEPTED into the queue
static volatile uint32_t g_fwTotal     = 0;

static QueueHandle_t g_fwQueue = nullptr;
static TaskHandle_t  g_fwTask  = nullptr;

struct FwMsg {
  uint8_t  kind;                     // 'B' begin, 'D' data, 'E' end
  uint16_t len;
  uint8_t  data[EVD_FW_CHUNK];
};

// [fw-ack-two-offsets] The ACK reports BOTH counters: bytes written to flash
// (progress) and bytes accepted into the queue (where the stream continues).
// Resuming from the written count while the receiver had queued data ahead of
// it made every resend a duplicate and deadlocked the transfer.
static inline void cdrFwSendAck(uint8_t status) {
  uint8_t buf[10];
  const uint32_t w = g_fwAckOffset;
  const uint32_t e = g_fwExpected;
  buf[0] = EVD_FW_SUB_ACK;
  buf[1] = (uint8_t)(w & 0xFF);
  buf[2] = (uint8_t)((w >> 8) & 0xFF);
  buf[3] = (uint8_t)((w >> 16) & 0xFF);
  buf[4] = (uint8_t)((w >> 24) & 0xFF);
  buf[5] = (uint8_t)(e & 0xFF);
  buf[6] = (uint8_t)((e >> 8) & 0xFF);
  buf[7] = (uint8_t)((e >> 16) & 0xFF);
  buf[8] = (uint8_t)((e >> 24) & 0xFF);
  buf[9] = status;
  // [fw-ack-must-send] Losing an ack makes the sender stall for its full
  // timeout and then rewind, which is what the "DATA phase stalls" bug really
  // was: the ack was dropped because the TX queue was full of audio copies.
  // Block briefly until it is queued (the writer can afford ~100 ms).
  for (int i = 0; i < 50; i++) {
    if (evdLinkSend(EVD_LINK_T_FW, buf, sizeof(buf))) return;
    vTaskDelay(pdMS_TO_TICKS(2));
  }
  LOGE("fw: ack %u could not be queued (link TX busy)", (unsigned)w);
}

// CRC-16/CCITT-FALSE, same polynomial as the link's frame CRC.
static inline uint16_t cdrFwCrc16Update(uint16_t crc, const uint8_t *d, size_t n) {
  for (size_t i = 0; i < n; i++) {
    crc ^= (uint16_t)d[i] << 8;
    for (int b = 0; b < 8; b++)
      crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
  }
  return crc;
}

// ---- writer task -----------------------------------------------------------
static void cdrFwWriterTask(void *) {
  uint16_t crcWant = 0;
  uint16_t crcRun  = 0xFFFF;
  uint32_t total   = 0;
  FwMsg m;

  uint32_t lastRxMs = 0;
  for (;;) {
    if (xQueueReceive(g_fwQueue, &m, pdMS_TO_TICKS(2000)) != pdTRUE) {
      // Nothing arrived for 2 s. If a transfer is open, say so: this is the
      // "sender waiting for an ACK we never send" case.
      if (g_fwStatus == 0 && g_fwTotal > 0) {
        LOGE("fw-dbg: idle 2 s mid-transfer (ack %u of %u, queue %u)",
             (unsigned)g_fwAckOffset, (unsigned)g_fwTotal,
             (unsigned)(g_fwQueue ? uxQueueMessagesWaiting(g_fwQueue) : 0));
      }
      continue;
    }

    if (m.kind == 'B') {
      total   = g_fwTotal;
      crcWant = (uint16_t)m.len;          // BEGIN carries the wanted CRC here
      crcRun  = 0xFFFF;
      g_fwAckOffset = 0;
      g_fwExpected  = 0;
      g_fwStatus = 0;
      LOGI("fw: receiving %u bytes (crc %04X), erasing partition", (unsigned)total, crcWant);
      LOGE("fw-dbg: BEGIN size=%u crc=%04X", (unsigned)total, crcWant);
      // [fw-abort-before-begin] A previous attempt that failed mid-way leaves
      // the Updater holding the OTA handle, and the next begin() then fails
      // with "No Error". Abort first so every attempt starts clean.
      Update.abort();
      if (!Update.begin(total)) {
        LOGE("fw: Update.begin failed (%s)", Update.errorString());
        g_fwStatus = 2;
      }
      LOGE("fw-dbg: erase done, begin %s", g_fwStatus == 0 ? "ok" : "FAILED");
      cdrFwSendAck(g_fwStatus == 0 ? EVD_FW_STATUS_OK : EVD_FW_STATUS_ERROR);
      continue;
    }

    if (m.kind == 'D') {
      if (g_fwStatus != 0) continue;
      static uint32_t dbgChunks = 0;
      if ((++dbgChunks % 32) == 0) {
        LOGE("fw-dbg: wrote %u chunks, offset %u", (unsigned)dbgChunks, (unsigned)g_fwAckOffset);
      }
      crcRun = cdrFwCrc16Update(crcRun, m.data, m.len);
      const size_t w = Update.write((uint8_t *)m.data, m.len);
      if (w != m.len) {
        LOGE("fw: write failed at %u: wrote %u of %u (%s)",
             (unsigned)g_fwAckOffset, (unsigned)w, (unsigned)m.len, Update.errorString());
        g_fwStatus = 2;
        cdrFwSendAck(EVD_FW_STATUS_ERROR);
        continue;
      }
      g_fwAckOffset += m.len;
      // ACK every 8 chunks, and ALSO as soon as the queue runs dry. The second
      // case matters: a chunk lost on the wire leaves the sender waiting for
      // an ack that the every-8 rule would not send until the NEXT window,
      // which deadlocked the transfer (sender waiting for 4500, receiver
      // holding 4500 but silent until 8000).
      if ((g_fwAckOffset % (EVD_FW_CHUNK * 8)) < m.len ||
          uxQueueMessagesWaiting(g_fwQueue) == 0) {
        LOGE("fw-dbg: ack %u", (unsigned)g_fwAckOffset);
        cdrFwSendAck(EVD_FW_STATUS_OK);
      }
      continue;
    }

    if (m.kind == 'E') {
      if (g_fwStatus != 0) { cdrFwSendAck(EVD_FW_STATUS_ERROR); continue; }
      if (g_fwAckOffset != total) {
        LOGE("fw: short image, got %u of %u", (unsigned)g_fwAckOffset, (unsigned)total);
        g_fwStatus = 2;
        cdrFwSendAck(EVD_FW_STATUS_ERROR);
        continue;
      }
      if (crcRun != crcWant) {
        LOGE("fw: crc mismatch run=%04X want=%04X", crcRun, crcWant);
        g_fwStatus = 2;
        cdrFwSendAck(EVD_FW_STATUS_ERROR);
        continue;
      }
      if (!Update.end(true)) {
        LOGE("fw: Update.end failed (%s)", Update.errorString());
        g_fwStatus = 2;
        cdrFwSendAck(EVD_FW_STATUS_ERROR);
        continue;
      }
      g_fwStatus = 1;
      LOGI("fw: image applied (%u bytes), rebooting", (unsigned)total);
      cdrFwSendAck(EVD_FW_STATUS_OK);
      vTaskDelay(pdMS_TO_TICKS(500));
      ESP.restart();
    }
  }
}

inline void cdrFwInit() {
  if (g_fwQueue) return;
  // 32 slots = 16 KB of pipelining between the link and flash writes.
  // [psram-fw-queue] This queue is never touched by the audio path, so it is
  // allocated from PSRAM: it is the largest non-speed-critical block on this
  // board. Encode stack, rawQueue and encodeQueue stay in internal DRAM.
  //
  // *** TEST WHEN HOME *** PSRAM is only used here (and by nothing else), so
  // a PSRAM fault would show up only during a coder-board OTA. Verify an OTA
  // still reaches the coder board, and that audio is unaffected during normal
  // playback, before trusting this.
  static StaticQueue_t s_fwQueueBuf;
  static FwMsg        *s_fwSlots = nullptr;
  if (!s_fwSlots) {
    s_fwSlots = (FwMsg *)heap_caps_malloc(32 * sizeof(FwMsg),
                                          MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  if (s_fwSlots) {
    g_fwQueue = xQueueCreateStatic(32, sizeof(FwMsg), (uint8_t *)s_fwSlots,
                                   &s_fwQueueBuf);
    LOGW("fw: chunk queue in PSRAM (%u B)", (unsigned)(32 * sizeof(FwMsg)));
  } else {
    g_fwQueue = xQueueCreate(32, sizeof(FwMsg));   // fall back to internal
    LOGW("fw: PSRAM unavailable, chunk queue in internal DRAM");
  }
  if (!g_fwQueue) { LOGE("fw: queue create failed"); return; }
  // 8 KB stack, core 1 next to the link tasks.
  xTaskCreatePinnedToCore(cdrFwWriterTask, "fwWriter", 8192, nullptr, 3, &g_fwTask, 0);
}

inline void cdrFwHandle(uint8_t sub, const uint8_t *p, uint16_t n) {
  if (!g_fwQueue) return;

  if (sub == EVD_FW_SUB_BEGIN) {
    if (n < 6) { cdrFwSendAck(EVD_FW_STATUS_ERROR); return; }
    const uint32_t size = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                          ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    if (size < 100 * 1024 || size > 3 * 1024 * 1024) {
      LOGE("fw: bad size %u", (unsigned)size);
      g_fwStatus = 2;
      cdrFwSendAck(EVD_FW_STATUS_ERROR);
      return;
    }
    g_fwTotal  = size;
    g_fwStatus = 0;
    FwMsg m;
    m.kind = 'B';
    m.len  = (uint16_t)p[4] | ((uint16_t)p[5] << 8);   // wanted CRC
    // The writer answers the BEGIN ACK once the partition is erased.
    if (xQueueSend(g_fwQueue, &m, pdMS_TO_TICKS(100)) != pdTRUE) {
      LOGE("fw: begin queue full");
      cdrFwSendAck(EVD_FW_STATUS_ERROR);
    }
    return;
  }

  if (sub == EVD_FW_SUB_DATA) {
    // [fw-data-layout] The link handler passes p AFTER the sub-type byte, so
    // the layout here is off(4) + data. Reading it as if the sub-type were
    // still present shifted the offset by one byte (0xE9000000 instead of the
    // real value) and rejected every chunk.
    if (n < 4) return;
    const uint32_t off = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                         ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    const uint16_t len = (uint16_t)(n - 4);
    // [fw-expected-vs-acked] Frames are pipelined: their offset runs AHEAD of
    // the written count by up to the sender's window. Comparing against
    // g_fwAckOffset rejected every frame after the first burst (off 4500 vs
    // ack 4000) and the transfer froze. Accept while the stream is contiguous
    // with what we have QUEUED; only the writer advances the ACK.
    if (off < g_fwExpected) {
      // A resend after the sender rewound: already queued or written.
      cdrFwSendAck(g_fwStatus == 0 ? EVD_FW_STATUS_OK : EVD_FW_STATUS_ERROR);
      return;
    }
    if (off != g_fwExpected) {
      static uint32_t lastDbg = 0;
      if (millis() - lastDbg > 1000) {
        lastDbg = millis();
        LOGE("fw: gap at %u (expected %u), asking sender to rewind",
             (unsigned)off, (unsigned)g_fwExpected);
      }
      cdrFwSendAck(g_fwStatus == 0 ? EVD_FW_STATUS_OK : EVD_FW_STATUS_ERROR);
      return;
    }
    if (len > EVD_FW_CHUNK) return;
    FwMsg m;
    m.kind = 'D';
    m.len  = len;
    memcpy(m.data, p + 4, len);
    // [fw-queue-backpressure] A full queue means flash is behind, which is
    // normal during a burst. Do NOT fail the transfer: leave the offset where
    // it is, drop this frame, and answer with the current offset so the sender
    // rewinds to it and continues. Only a real write/CRC failure is fatal.
    if (xQueueSend(g_fwQueue, &m, 0) == pdTRUE) {
      g_fwExpected += len;   // only once the chunk is safely queued
    } else {
      // Flash is behind: tell the sender where we really are and let it
      // resend from the written offset.
      cdrFwSendAck(g_fwStatus == 0 ? EVD_FW_STATUS_OK : EVD_FW_STATUS_ERROR);
    }
    return;
  }

  if (sub == EVD_FW_SUB_END) {
    FwMsg m;
    m.kind = 'E';
    m.len  = 0;
    if (xQueueSend(g_fwQueue, &m, pdMS_TO_TICKS(100)) != pdTRUE) {
      cdrFwSendAck(EVD_FW_STATUS_ERROR);
    }
    return;
  }
}
