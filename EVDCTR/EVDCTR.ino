// ############################################################################
//  EVDCTR - Enkelvoud transport board (ESP32-S3 N16R8)
//
//  Board 3 of the split stack. This is the former EnkelvoudServer with the
//  PCM/Opus engine removed: Bluetooth I2S capture, the volume pot and
//  opus_encode() now live on EVDCDR, which sends framed Opus over UART.
//  Everything with a network stack stays here, unchanged: zones, players,
//  peers, dashboard, DLNA, OTA, USB UAC.
//
//  See EVDSPLIT.md in the parent folder for wiring, the frame format and the
//  core map. The large block comment below describes the MERGED firmware and
//  is kept because most of it still applies to the modules this board runs.
//
//  Core policy (requested): WiFi send/receive on core 0 only.
//    core 0 - WiFi/lwIP, AsyncTCP, udpSend, clockSync
//    core 1 - loop(), link RX/TX, PCM forwarder, USB feed, DLNA HTTP fetch
// ############################################################################
// ---- Versioning ------------------------------------------------------------
// Always update this field with latest patch updates
#ifndef EVD_FW_VERSION
#define EVD_FW_VERSION "3.9.7.0"   // split: transport board (see EVDSPLIT.md)
// 3.9.7.0: [split] PCM/Opus engine moved to EVDCDR. This board keeps the
//          network side and receives framed Opus over UART. Adds the CDR/link
//          telemetry in /api/state + /api/stats and the diagnostic recorder's
//          "CDR Encoder Board / Link" section, plus the link RX flood guard
//          that stops a floating RX line from pinning core 1 at 100 %.
// 3.9.6.6: [dashboard-pc-parity] Advanced and Zones now look like the PC
//          dashboard (EnkelvoudPC/web/dashboard.html), which is the design
//          reference for both servers.
//          Advanced: the five stacked cards (Mode / Target Quality / Target
//          Buffer Latency / Opus Sample Rate / Transport-Buffer), their hints
//          and the per-field lock buttons are gone. It is one flat list -
//          Mode, Target Bitrate, Buffer, Complexity, VBR, VBR constraint,
//          Signal, Application, Decoder rate - over Save / Revert / Load
//          Defaults, and every row is a live control like on the PC. The
//          Transport-Buffer diagnostics card was dropped with it.
//          Zones: rooms use the PC card - name | volume slider | % | mute
//          icon | Del on one header row, node chips below - instead of the
//          stacked "Room Volume" row and "Mute Room" pill. The action bar is
//          the PC's four plain pills, and the servers card shows the
//          this/leader markers.
//          Dashboard gzip 52606 bytes.
// 3.9.6.5: [quiet-label-fixed] The Quiet pill no longer renames itself to
//          "Quiet ON". The longer label widened the pill and shifted Add Room,
//          EQ and Mute all sideways on every toggle. The label is now always
//          "Quiet": the green active fill is the on/off indicator and the
//          tooltip still reads "Quiet Mode is ON for every room". Dashboard
//          gzip 54498 bytes.
// 3.9.6.4: [action-bar-single-binding] The Zones action-bar pills were bound
//          twice - the inline onclick= in the markup plus an
//          addEventListener('click') in the same script - so one tap ran each
//          handler twice and the two toggles cancelled themselves out:
//          Mute all sent muted:true then muted:false (4 POSTs, every room back
//          on) and Quiet sent quietMode:true then false, so neither ever
//          changed anything. EQ was the only pill that looked alive because
//          re-opening an open panel is idempotent. Now one binding: Mute all
//          sets every room's own muted flag, so any room can be unmuted
//          afterwards and the rest stay muted; Quiet posts once and stays on.
//          Analyze loses nav-btn-primary so it reads as a menu button instead
//          of the selected tab. Dashboard gzip 54512 bytes.
// 3.9.6.3: [complexity-editable] Advanced > Encoding never pulled the stored
//          preset at page load: it has one panel, already marked active, and
//          no sub-tab button survives to call openSubTab('adv-encoding'), so
//          loadEncoderSettings() never ran. Every field therefore showed the
//          hardcoded markup values, and Complexity - the one field with no
//          lock button - stayed in its read-only `auto` look with the number
//          input hidden, so it could not be edited at all. The form now loads
//          once at boot, complexity is pinned manual so it is always a number
//          box, and a re-render no longer overwrites a field being typed in.
//          Factory default complexity is 4 for every mode (was 8 in the
//          dashboard markup and in currentOpusComplexity; the per-mode NVS
//          presets already used 4). Dashboard gzip 54243 bytes.
// 3.9.6.2: [server-name-save] Persist server_name immediately to NVS in
//          handleApiConfig, preventing settings loss on reboot.
// 3.9.6.1: unmute fade only, volume path untouched
// 3.9.5.1: [eq-presets + phone action bar] The EQ panel gains a Preset
//          dropdown - Custom, Flat, Pop, Rock, Jazz, Classical, EDM, Vocal -
//          with the same eight curves on the PC dashboard. Picking one loads
//          its curve; moving any band afterwards switches the selection to
//          Custom and saves that as the custom curve. The selection and the
//          custom curve persist in NVS (eq_preset, eq_c0..eq_c9) and travel
//          in /api/audio/eq as "preset"/"custom". The zones action bar is now
//          one row that never wraps: Add Room, EQ, Quiet and Mute all divide
//          the width and shrink label, icon and padding with the viewport,
//          so they line up side by side on a phone. PS% pill removed from the
//          header (PSRAM is not part of the audio budget the operator acts
//          on). Dashboard gzip 51714 bytes - if the serial log says
//          otherwise, the board is still running the previous binary.
// 3.9.5.0: [eq-10-band] A real 10-band peaking equalizer on the server, the
//          same one the PC dashboard drives: EVDEq.h (RBJ peaking biquads,
//          Q=1.4142, ISO octave bands 31.5 Hz..16 kHz, +/-12 dB, a band above
//          0.9 x Nyquist skipped, flat or disabled = bit-exact bypass) runs
//          in audioProcessingTask before quiet mode, GET/POST /api/audio/eq
//          serve and persist it in the PC's JSON shape, and the dashboard's
//          EQ pill opens the band panel. Quiet ON now turns the pill green
//          and its label reads "Quiet ON". Dashboard gzip 49874 bytes.
// 3.9.4.12: [zone-action-bar] EQ / Quiet / Mute all respond on a phone.
//           EQ, Quiet and Mute all had no onclick= at all, so tapping them
//           could only ever do nothing; the bar now binds all four pills in
//           JS as well, presses show while the finger is down, and EQ says
//           plainly that the equalizer is not implemented yet. Dashboard
//           gzip is 47955 bytes - if the serial log says otherwise, the
//           board is still running the previous binary.
// 3.9.4.11: [dashboard-layout] Dashboard rework, visible on the first load
//           after flashing: CPU/RAM/PS pills under the title, menu is
//           Zones / Network / Source / DLNA / Update / Analyze, Source is the
//           BT/USB/AUX input selector, DLNA is its own page, Advanced is
//           Encoding only, the Servers election card and master volume are
//           gone, Quiet/Mute-all are the PC's pill buttons, and every node
//           chip plus room header shows reported latency. If the page still
//           looks old after flashing, this version string on the dashboard
//           tells you the board is running the previous binary.
// 3.9.4.10: source-board link honesty + BT/USB disagreement after a source
//          OTA. SRC:<x> is now always followed by CMD:GET_BT_DEVICES, so the
//          source answers with SRCSTAT and lastHeartbeatMsCache stops ageing
//          out (/api/source/info no longer reports link:false while the
//          source is clearly logging). A source-only OTA re-asserts the
//          server's boot source afterwards: the source reboots into BT while
//          the server may be on its own USB input, which is exactly
//          "USB works, Bluetooth doesn't" after an update.
// 3.9.4.9: audioEncode stack is now 24 KB and comes from INTERNAL DRAM via
//          xTaskCreateStaticPinnedToCore. The 3.9.4.3 (16 KB) and 3.9.4.8
//          (32 KB) bumps only changed the depth argument and both still hit
//          "Stack canary watchpoint triggered (audioEncode)" with the same
//          backtrace: this SDK has CONFIG_FREERTOS_TASK_CREATE_ALLOW_EXT_MEM,
//          so the port allocates task stacks with MALLOC_CAP_SPIRAM and the
//          encoder stack was not guaranteed internal. Boot log now prints
//          "audioEncode task: 24576 B stack from INTERNAL DRAM (static)".
// 3.9.4.8: audioEncode task stack 16 KB -> 32 KB. The 16 KB bump in 3.9.4.3
//          was still too small: esp32_opus builds libopus with USE_ALLOCA, so
//          every opus_encode VARDECL lands on the task stack (18-21 KB for a
//          48 kHz stereo frame), and the canary tripped in run_prefilter
//          again. See [encode-stack-budget] in EnkelvoudServer.ino.
// 3.9.4.4: peer beacons carry the fleet node list; a standby displays the
//          leader's nodes and, on takeover, sends server_ready to them so the
//          failover is instant instead of waiting for node re-discovery.
// 3.9.4.3: raise the audioEncode task stack 8 KB -> 16 KB. opus_encode's CELT
//          path overflowed the old stack (stack-canary watchpoint in
//          celt_preemphasis) once a session encoded at 48 kHz, boot-looping
//          the board.
// 3.9.4.2: fix /api/state invalid JSON (peer election fields were appended
//          inside the still-open "zones":[ array), which broke the dashboard
//          and any client parsing state while a peer server was present.
// 3.9.4.1: election ties now favour the longest-running server (an incumbent
//          leader is not displaced by a tied newcomer); mDNS is owned by the
//          leader only; a booting board starts as a standby instead of briefly
//          claiming leadership, discovery and mDNS.
// 3.9.4.0: P3 - multi-server peer beacons + "servers decide" election on UDP
//          :4205. Only the elected leader answers discovery / accepts
//          registrations / sends audio; /api/servers* expose and set priority.
// 3.9.3.1: P2 - new nodes stay unassigned in a Discovered pool and are muted
//           until dragged into a room; /api/state players carry "assigned".
// 3.9.3.0: OTA upload works again (spool partition back to 7.9 MB, remount
//           check at boot); USB source selectable again (EspUsbDevice was
//           being compiled out by the __has_include detection)
#endif
#define FW_VERSION EVD_FW_VERSION

static const char *SETTINGS_VERSION = "v2.0.7";

/*
  ============================================================================
  EnkelvoudServer (ESP32-S3)
  I2S / USB / NETWORK AUDIO -> Opus Encoder -> UDP unicast to player nodes

  Transport: Opus frames are fanned out over UDP unicast to each registered
  subscriber on audio :4202 and ctrl :4203. A separate request/response
  clock-sync exchange runs on :4204 (server receives sync_req, replies to
  the node's source port). Registration, heartbeats and node stats stay
  HTTP. The 30 s authoritative time_sync broadcast rides the ctrl channel
  (sendAuthoritativeTimeSync() -> sendCtrlToSubscriber()), not :4204.
  DLNA/UPnP MediaRenderer support adds a second audio ingress (HTTP WAV
  pulled from a controller), fed into the same rawQueue as the local
  I2S/USB paths.

  ============================ Project files ================================

  --- Inline headers (all in the same translation unit) ---------------------

  EVDState.h
      Every mutable global: ServerInputSource enum, audioBufferMs +
      per-mode ModeEncSettings presets, queues, stats counters (incl. the
      DLNA statNet* counters), all mutexes, source-log ring, LOG ring,
      Opus runtime variables (g_new* / g_current* / g_pendingOpusSampleRate).
      Included first because every other header references these symbols.

  EVDHelpers.h
      Cross-task helpers. PrefsGuard RAII for the NVS mutex; lockFor/
      unlockFor; find/prune/snapshot for the subscriber table and player
      list; String escaping (jsonEscape, htmlEscape, sanitizeServerName).
      Also forward-declares the OTA flags so EVDWiFi.h can gate on them
      before EVDOTA.h is reached.

      Every symbol forward-declared in EnkelvoudServer.ino is DEFINED
      inline in one of these headers; the inline keyword on the first
      declaration is load-bearing for multi-TU safety
      ([inline-forward-decls]).

  EVDWiFi.h
      WiFi bring-up. startSetupAccessPoint (AP fallback), setup_wifi_sta
      (STA with event handler, mDNS), UDP discovery responder, network-
      test task, WiFi scan endpoints, handleRestart. Also owns the per-mode
      encoder preset load/save to NVS and applyModeSettingsToLive() — the
      single point that copies a mode preset into the live encoder vars.

      Every mutating handler here is OTA-gated ([ota-gate-save],
      [ota-gate-scan], [ota-gate-restart]): an NVS write, a WiFi scan, or
      an ESP.restart() during Phase 1/2 of a node push stalls or resets
      the TCP upload socket.

  EVDUDP.h
      UDP transport. setup_udp_transport() creates ctrlMutex and binds
      the three sockets; udpSendTask paces opusQueue→subscribers (with the
      absolute frame schedule and stale-backlog handling); sendCtrlToSubscriber;
      handleClockSyncRequests + clockSyncTask (RTT sync responder); the
      30 s authoritative time_sync broadcast. Never touches I2S or HTTP.

  EVDAudio.h
      The audio pipeline. ResamplerToOpusRate (Catmull-Rom cubic with
      ratio-1 fast path), quiet-mode biquad + peak limiter, anti-alias
      24 kHz filter, setup_opus / handleEncoderRecreate. Owns the three
      tasks: audioReadTask (I2S DMA / USB / NETWORK-yield), audioProcessing-
      Task (rate estimator, two-stage resample, quiet, volume →
      encodeQueue), audioEncodeTask (opus_encode → opusQueue), plus
      setup_queues_and_tasks().

  EVDDLNA.h
      DLNA/UPnP MediaRenderer. dlnaSsdpTaskFn announces/responds on
      239.255.255.250:1900; description.xml + 3 SCPD XMLs; SOAP handlers
      for AVTransport / RenderingControl / ConnectionManager. When the
      controller calls SetAVTransportURI + Play, dlnaFetchTaskFn opens the
      URI as HTTP WAV, resamples to 48 kHz (via a second Resampler instance
      owned here), and pushes RawChunk into rawQueue. Sets
      serverInputSource = SRC_FROM_NETWORK on entry and restores
      dlnaPrevSource on Stop. Exposes dlnaStartFetch / dlnaStopFetch /
      initDlna, plus the dlnaPlaying / dlnaPaused / dlnaVolume (volatile
      int) flags that EVDPlayers.h and EVDMain.h reference.

  EVDUsb.h
      USB Audio Class (UAC1) device. startServerUsbAudio enumerates a
      48 kHz 16-bit stereo speaker via EspUsbDevice; readServerUsbAudio
      drains it; pollUsbAudioEvents mirrors Windows volume/mute into the
      gUsbHostVolumeDb256 / gUsbHostMuted diagnostics. stopServerUsbAudio
      uses gUsbLifecycleMutex to tear down cleanly against a blocked read.
      Compiled out (no-op stubs) when EVD_HAS_USB_DEVICE_LIB == 0.

  EVDZones.h
      Zone CRUD. serializeZones/loadZonesFromNVS (bar-encoded NVS string),
      saveZonesToNVS (defers to loop() via settingsDirty — no flash from
      the HTTP task), and the five HTTP handlers (create / delete / move /
      config / remove-node). All validate the alphanumeric-only zone name
      rule and re-broadcast config after every mutation.

  EVDPlayers.h
      Player registration + heartbeat (handlePlayerRegistration), receiver
      UART link parser (handleReceiverLink), setReceiverSource /
      bridgeSendReceiverCmd, per-node perf (updateNodePerf),
      sendZoneConfigToIp, broadcastNodeConfig, and
      the /api/config | /api/source | /api/cmd | /api/audio/encoding*
      handlers. Also defines handleNodeStats (/api/node_stats) and
      handleOtaResult (/api/player/ota_result). Calls dlnaStopFetch() at
      the top of handleApiSourceBridge so any manual source change cleanly
      hands the rawQueue back.

  EVDRoutes.h
      setup_http_server(). Single point of route registration for every
      HTTP endpoint: OTA (plan/status/apply/upload/delete), the new DLNA
      endpoints (/description.xml, /upnp/scpd/*.xml, /upnp/control/*,
      /upnp/event/*), the dashboard (gzip-compressed, served from
      EVDCTRL_GZ.h), network config, /api/state /api/stats /api/log/*,
      /api/player/*, /api/audio/encoding*, /api/zones/*, /api/source*,
      /api/bt/*, and /api/discover. Calls server.begin() as the last action.

  EVDMain.h
      setup() and loop() — non-inline (Arduino main.cpp needs external
      linkage). setup_serial logs the reset reason + dashboard gzip size.
      Boot sequencing is load-bearing: createSyncPrimitives → LittleFS
      format-once → loadWiFiSettings → loadZonesFromNVS → setup_wifi_sta
      → mDNS → setup_opus → configureQuietFilters → setupDiscoveryResponder
      → setup_udp_transport → setup_http_server → initDlna →
      clockSyncTask → setupReceiverLink → restore boot source →
      setup_i2s_in → 2 s resampler seed → setup_queues_and_tasks.
      loop() drives factory-reset pin, otaCheckStuckJob, serviceVolumePot,
      discovery, deferred NVS flush, rate-change
      broadcast, 15 s stats window (with DLNA counter reset), rate
      anomaly detector, and GET_BT_DEVICES poll.

  EVDOTA.h
      OTA manager. Spool scanner (LittleFS /ota_spool), otaPushToNode
      (HTTP multipart with per-chunk retry), otaPushToSource (UART
      OTA_BEGIN|DATA|END protocol with CRC-16 + MD5), the otaJob task
      (sequenced: source → nodes → server, then ESP.restart), the per-
      target completion tracking, the stuck-job watchdog
      otaCheckStuckJob, and the /api/ota/{plan,status,apply,upload,delete}
      handlers with all the fragmentation and lock-timeout guards.

  EVDSTS.h
      /api/state and /api/stats JSON endpoints. Both use a single
      beginResponse(200, ..., body) — NOT AsyncResponseStream — so the
      response is one Content-Length-framed body instead of ~50–70 small
      chunked writes. This is the biggest fixed-cost win on a heap that is
      already at 90 %. handleApiState skips the heavy JSON during OTA and
      returns only the scalar fields the dashboard still needs. Includes
      the CPU-delta wrap-safe statistics, heap / DMA / PSRAM pills, the
      per-task CPU breakdown, and the encoder-state passthrough fields.

  --- Generated headers (do not hand-edit) ----------------------------------

  EVDCTRL_GZ.h
      Gzip-compressed copy of the dashboard HTML. Generated from EVDCTRL.h
      by gen_gz.py / gen_gz.bat. Served by server.on("/") with
      Content-Encoding: gzip. STALE-FILE HAZARD: if you edit EVDCTRL.h and
      forget to regenerate this header, the build succeeds and the OLD
      dashboard is served with no warning. setup_serial() logs the size
      as a fingerprint — compare against gen_gz.py's printed length.

  --- Editable dashboard sources -------------------------------------------

  EVDCTRL.h
      The dashboard, as a PROGMEM string. Single file containing HTML +
      CSS + the entire <script> block that drives Zones / Network /
      Advanced (Status/Source/Encoding) / Update tabs, the OTA wizard,
      the diagnostics recorder, and the WiFi scan modal. EVDCTRL_GZ.h is
      derived from this file — this is the file you edit.

  EVDNTW.h
      Standalone network-setup page served at GET /settings when the
      AP fallback is active. Minimal HTML form + WiFi scan modal, self-
      contained. Independent of the main dashboard. Pulled in by
      EVDWiFi.h; defines EVDNTW_HTML_TEMPLATE and networkSettingsPage().

  --- Non-C++ project files ------------------------------------------------

  EnkelvoudServer.ino
      This file. Includes the headers in the load-bearing order below,
      defines the pin/audio constants, the POD structs (RawChunk,
      OpusPacket, EncodeFrame, Subscriber, PlayerNode, Zone, NodePerf),
      and the forward declarations. No logic lives here beyond the
      merged-in EVDProtocolCompat.h and EVDConfig.h blocks.

      RawChunk and OpusPacket sizing is deliberately 16 slots each
      ([raw-queue-16-measured] / [opus-queue-len-16]) so a future edit
      to one cannot silently mismatch the encoder drain rate against the
      pacer input rate.

  build_opt.h
      Build flags. FreeRTOS run-time statistics for the CPU pills;
      LWIP pool sizes (pbuf pool, sockets, TCP window); AsyncTCP
      pinning (core 0, pri 1); Arduino core selection.

  partitions.csv
      Flash layout: 2 × 4 MB OTA app partitions + 7.9 MB LittleFS (used
      as the OTA spool) + NVS + coredump + otadata. Changing these breaks
      existing firmware binary compatibility.

  ============================ Include order ================================

  The order below is load-bearing. Each header assumes the symbols
  introduced by everything above it in this list.

    EVDState.h      no deps; defines every shared global
    EVDHelpers.h    uses EVDState globals (mutexes, subscribers[], playerNodes)
    EVDEq.h         no deps beyond EVDState (g_opusSampleRate); the 10-band
                    peaking EQ applied to the master frame before Opus,
                    ported from the PC's enkelvoud/eq.py
    EVDWiFi.h       uses EVDHelpers (PrefsGuard, jsonEscape); also owns
                    the per-mode encoder preset load/save to NVS
    EVDNTW.h        pulled in by EVDWiFi.h; defines EVDNTW_HTML_TEMPLATE
                    and networkSettingsPage() served at GET /settings
    EVDUDP.h        uses EVDHelpers (lockFor/unlockFor, snapshotSubscribers);
                    defines ctrlMutex, setup_udp_transport, udpSendTask
    EVDAudio.h      uses EVDState + EVDHelpers + EVDUsb (USB read path);
                    defines ResamplerToOpusRate, rawQueue producers,
                    g_rateEstimatorNeedsReset
    EVDDLNA.h       uses EVDAudio (RawChunk, ResamplerToOpusRate, the rate-
                    estimator reset flag) + EVDState (rawQueue); exposes
                    dlnaStopFetch / dlnaPlaying / dlnaPaused / initDlna
    EVDZones.h      uses EVDHelpers (snapshot); forward-declares the
                    EVDPlayers config-push symbols it calls
    EVDPlayers.h    uses EVDDLNA (dlnaStopFetch/dlnaPlaying/dlnaPaused) +
                    EVDUsb (start/stop); defines handleApiConfig,
                    broadcastNodeConfig, updateNodePerf, handleNodeStats,
                    handleOtaResult
    EVDEqApi.h      uses EVDEq + EVDHelpers (accumulateReqBody, PrefsGuard);
                    serves GET/POST /api/audio/eq in the PC server's JSON shape
    EVDRoutes.h     uses EVDDLNA handlers + EVDOTA + EVDSTS + EVDCTRL_GZ;
                    calls server.begin()
    EVDMain.h       uses EVDRoutes (setup_http_server) + EVDDLNA (initDlna) +
                    EVDAudio (setup_opus, setup_i2s_in,
                    setup_queues_and_tasks); defines setup() + loop()

  ============================ Task layout ==================================

  Core 0:
    WiFi / lwIP      pri 18-23  system
    audioRead        pri 4      I2S DMA drain OR USB read;
                                yields 50 ms in NETWORK mode
    clockSync        pri 4      UDP clock sync responder
    udpSend          pri 3      Opus→subscribers pacer
    audioProc        pri 2      resample + quiet + volume → encodeQueue
    dlnaSsdp         pri 2      SSDP announce/respond
    AsyncTCP         pri 1      HTTP
    loop()           pri 1      factory reset, pot, discovery, NVS flush

  Core 1:
    audioEncode      pri 5      opus_encode() — sole occupant
    dlnaFetch        pri 2      HTTP WAV fetch → rawQueue
                                (spawned on Play, joined on Stop)

  ============================================================================
*/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <algorithm>
#include <vector>
#include <cmath>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <esp_heap_caps.h>
#include <driver/i2s.h>
#include <ArduinoJson.h>
#include <HardwareSerial.h>
#include "opus.h"
// [usb-lib-detect] The UAC library MUST be included unconditionally.
// arduino-cli only adds a library to the include path after a bare
// #include of it fails during discovery; wrapping it in __has_include()
// hides that failure, so the library was never found, USB was compiled out
// (EVD_HAS_USB_DEVICE_LIB 0), and every USB source select answered 501
// "no_library" -> dashboard toast "Source change not accepted".
// Build without the library only by passing -DEVD_HAS_USB_DEVICE_LIB=0.
#ifndef EVD_HAS_USB_DEVICE_LIB
  #define EVD_HAS_USB_DEVICE_LIB 1
#endif
#if EVD_HAS_USB_DEVICE_LIB
  #include <EspUsbDevice.h>
#endif

// ============================================================================
//  MERGED FROM EVDProtocolCompat.h
// ============================================================================
struct AudioCompatDecision {
  bool        compatible;
  int         negotiatedProtocolVersion;
  const char *reason;
};

inline AudioCompatDecision evaluateAudioCompatibility(int declaredProtocolVersion,
                                                       int serverProtocolVersion) {
  if (declaredProtocolVersion < 0) {
    return AudioCompatDecision{ false, 0, "no_protocol_declared" };
  }
  if (declaredProtocolVersion < serverProtocolVersion) {
    return AudioCompatDecision{ false, 0, "player_protocol_too_old" };
  }
  if (declaredProtocolVersion > serverProtocolVersion) {
    return AudioCompatDecision{ true, serverProtocolVersion, "negotiated_down" };
  }
  return AudioCompatDecision{ true, serverProtocolVersion, "ok" };
}

// ============================================================================
//  MERGED FROM EVDConfig.h
// ============================================================================
// ---- Pin assignments -------------------------------------------------------
// [pins-moved-to-cdr] The Bluetooth I2S input (15/16/17) and the volume pot
// (GPIO7) live on EVDCDR now. This board keeps only what it still owns:
//
// [link-pins-straight] The harness is wired row-to-row: see [harness-layout] below.
// The CDR keeps its roles (4 = RX, 5 = TX, 6 = READY), so this board must
// take the OPPOSITE roles on the same numbers:
//
//   GPIO4   link TX   -> CDR GPIO4 (RX)
//   GPIO5   link RX   <- CDR GPIO5 (TX)
//   GPIO6   link READY<- CDR GPIO6 (READY beacon)
//   GPIO9   source UART TX -> EnkelvoudSource control/telemetry
//   GPIO10  source UART RX
//   GPIO19/20  USB D-/D+ (UAC device, unchanged)
//   GPIO21  factory reset
//
// [harness-layout] Side-by-side build: the coder board sits face up on the
// left and this board is flipped over on the right, so the two J3 (right-hand)
// edges face each other and their rows line up one for one. J3 row 4 is GPIO1,
// row 5 is GPIO2, row 6 is GPIO42, and rows 21/22 are both GND - there is no
// power pin on J3 at all, so a stray bridge cannot reach 5V.
//
// Keep this in step with EVD_CDR_HARNESS_J3 in EVDCDR.ino.
#ifndef EVD_CTR_HARNESS_J3
#define EVD_CTR_HARNESS_J3 2
#endif

#if EVD_CTR_HARNESS_J3 == 2
static const int pinLinkTx    = 40;   // J3 row 8 -> CDR RX (GPIO40)
static const int pinLinkRx    = 41;   // J3 row 7 <- CDR TX (GPIO41)
static const int pinLinkReady = 39;   // J3 row 9  <- CDR READY (GPIO39)
#elif EVD_CTR_HARNESS_J3 == 1
static const int pinLinkTx    = 2;    // J3 row 5 -> CDR RX (GPIO2)
static const int pinLinkRx    = 1;    // J3 row 4 <- CDR TX (GPIO1)
static const int pinLinkReady = 42;   // J3 row 6  <- CDR READY (GPIO42)
#else
// GPIO4/5/6 were the unused DAC declarations in the merged firmware, so they
// are free here.
static const int pinLinkTx    = 4;    // -> CDR RX (GPIO4)
static const int pinLinkRx    = 5;    // <- CDR TX (GPIO5)
static const int pinLinkReady = 6;    // <- CDR READY (GPIO6)
#endif

// [src-uart-harness] Source 33 (its TX) -> CTR GPIO9 (this board's RX),
// source 32 (its RX) <- CTR GPIO10 (this board's TX). These are the pins the
// pre-split firmware used for the same link, so the pads are known good;
// GPIO15/16 read a fitted jumper but would not carry UART traffic.
static const int pinSrcUartTx = 10;
static const int pinSrcUartRx = 9;

// ---- Defaults --------------------------------------------------------------
const char *DEFAULT_WIFI_STA_SSID     = "";
const char *DEFAULT_WIFI_STA_PASSWORD = "";
const char *default_ap_ssid           = "Enkelvoud Server";
const char *default_ap_password       = "";

#define WIFI_CONNECT_TIMEOUT_MS 3000
#define WIFI_TEST_TIMEOUT_MS   15000

// ---- Factory reset ---------------------------------------------------------
#define PIN_FACTORY_RESET     21
#define FACTORY_RESET_HOLD_MS 3000

// ---- Audio format ----------------------------------------------------------
#define SOURCE_SAMPLE_RATE      48000
// [opus-sample-rate]
// Runtime-switchable between 48000 and 24000 Hz from the dashboard
// (Advanced > Encoding). Changing it re-creates the encoder on the audio
// task and tells every node to re-create its decoder at the matching rate
// via opusSampleRate in ctrl packets + registration responses.
// Frame duration stays 20 ms in both cases (960 samples @ 48k, 480 @ 24k).
#define OPUS_SAMPLE_RATE_48K    48000
#define OPUS_SAMPLE_RATE_24K    24000
#define OPUS_SAMPLE_RATE_DEFAULT OPUS_SAMPLE_RATE_48K
#define OPUS_FRAME_MS           20
#define CHANNELS                2
#define OPUS_BITRATE            96000
// [packet-cap-nodeside-alignment]
// The player firmwares cap their UDP receive buffer at MAX_OPUS_PACKET_LEN
// (1024 on the ESP32-S3 node as of the 1024/32 rebalance). A frame that
// exceeds that is silently dropped at udpAudioTask AND again in
// enqueueAudioPacket; the second drop path does not advance expected_seq,
// so the node's next real frame looks like a gap and PLC fires. That is
// the exact "single click on every loud transient" symptom operators
// report when they push the bitrate slider past ~150 kbps with VBR
// Constraint off. 1024 covers 192 kbps CBR (480 B/frame avg) plus 2.1x
// VBR peak headroom; higher bitrates need a coordinated node bump too.
#define OPUS_MAX_PACKET_BYTES 1024

// ---- Buffers ---------------------------------------------------------------
#define I2S_PORT_IN           I2S_NUM_0
#define I2S_PORT_OUT          I2S_NUM_1
#define I2S_READ_CHUNK_BYTES  1024

// [raw-queue-16-measured]
// Was 32 (= 640 ms at 50 fps). Field recording 2026-11-13 shows
// rawQueueDepth: 0 in every one of 310 samples across 558 s. The
// encoder drains at exactly 50 fps (audioProc produces, audioEncode
// consumes), so 32 slots is 6x the natural dwell. 16 slots = 320 ms is
// still above every preemption window the S3 can produce (longest
// observed i2s_read() stall: 42 ms at the 8×256 DMA ring depth).
// Saves 16 slots × 1036 bytes ≈ 16.6 KB of internal DRAM — the single
// largest safe heap recovery available on a build already at 92 %.
// If a future >40 % CPU WiFi storm ever overflows it, the source is
// the WiFi task priority, not this queue depth.
#define RAW_QUEUE_LEN   16
// N16R8: 16 (was 8). 16 slots = 320 ms of buffering at 50 Hz, giving
// the pacer room to absorb a slow UDP-burst window (AsyncTCP contention
// on Core 0 during an HTTP poll) without dropping an encoded frame.
// At OPUS_MAX_PACKET_BYTES=1024 the queue is 16 × 1036 = ~16.6 KB DRAM;
// on N16R8 that is free. A single opusDroppedLastWin > 0 is now only
// possible when the encoder itself overruns, never when the pacer is
// merely behind schedule.
#define OPUS_QUEUE_LEN  16

// [core-split-encode-queue] 4 slots (80 ms of 20 ms frames). AudioProc
// (core 1) produces one frame per ~20 ms; audioEncode (core 0) drains it.
// 4 gives 80 ms of preemption slack for the encoder against WiFi bursts.
#define ENCODE_QUEUE_LEN 4
// [encode-stack-budget] audioEncode task stack, in bytes, allocated from
// INTERNAL DRAM in setup_queues_and_tasks(). Budget for one 20 ms frame at
// 48 kHz stereo, all on the stack because esp32_opus builds libopus with
// USE_ALLOCA (config.h) rather than NONTHREADSAFE_PSEUDOSTACK:
//   opus_encode_native  pcm_buf ~2.5K + pcm_silk ~3.8K + tmp_prefill + ec_enc
//   celt_encode_with_ec ~6-8K, run_prefilter + dynalloc ~1.5K,
//   tonality_analysis (FFT + downmix) ~3.2K, FreeRTOS context ~0.6K,
//   printf/LOGI depth ~1K  =>  ~18-21 KB worst case.
// 24576 leaves ~3 KB headroom over the worst case; it is NOT the 8 KB the
// old comment claimed. Do not shrink without re-reading the ALLOC() sites.
#define ENCODE_STACK_BYTES 24576
// ---- UDP transport ---------------------------------------------------------
#define AUDIO_UDP_PORT      4202
#define CTRL_UDP_PORT       4203
#define CLOCK_SYNC_UDP_PORT 4204
// [ram-save-subscribers] Was 32. 16 is well above every deployment in
// the field. Hard cap: nodes beyond this are rejected in
// findOrCreateSubscriberLocked(). Saves ~1.3 KB DRAM in the subscriber
// table plus ~0.3 KB in udpSendTask's snapBuf.
#define MAX_UDP_SUBSCRIBERS 16
#define MAX_SEND_FAILURES_BEFORE_SKIP 10

// [pending-max-frames-measured]
// Empirically 4096 was a guess, 8192 was a guess, and the recorded
// session (310 samples over 558 s) showed pendingBufPeakDepthLastSec
// peak at 1170 frames — 28 % of 4096, 14 % of 8192 — with
// pendingBufDroppedTotal = 0 across the entire window. Neither value
// is justified by measurement; 4096 is the smaller of the two and
// leaves 16 KB DRAM to the heap that is currently at 92 % / maxAlloc
// 45 KB on this exact hardware. Reverted to 4096.
//
// If a real >4 % source-rate mismatch is ever observed in production
// (pendingBufDroppedTotal > 0 in /api/stats), the correct fix is to
// widen the adaptive resampler's fast-commit threshold, NOT to grow
// this buffer. Growing a buffer to absorb a debounce gap is an
// unbounded DRAM tax on every boot; shortening the debounce is
// bounded. See updateInputRateEstimate() in EVDAudio.h for the
// fast-commit path.
//
// If a future board has headroom AND a measured peak > 3000, add a
// runtime diagnostic via /api/stats (pendingBufPeakDepthLastSec is
// already there) and raise only after seeing that number cross 3000
// in a real recording.
#define PENDING_MAX_FRAMES 4096

// ---- USB Audio Class -------------------------------------------------------
// EVD_HAS_USB_DEVICE_LIB is decided next to the EspUsbDevice include above.
#define EVD_USB_VID 0x303a
#define EVD_USB_PID 0x40e0

// ---------------------------------------------------------------------------
//  Audio wire protocol (unchanged - see original comments for full docs)
// ---------------------------------------------------------------------------
#define AUDIO_PROTO_MAGIC   0xE1D0
#define AUDIO_PROTO_VERSION 2
#define AUDIO_HDR_MAGIC_BYTES       2
#define AUDIO_HDR_VERSION_BYTES     1
#define AUDIO_HDR_FLAGS_BYTES       1
#define AUDIO_HDR_SEQ_BYTES         4
#define AUDIO_HDR_CAPTURED_MS_BYTES 4
#define AUDIO_HEADER_BYTES (AUDIO_HDR_MAGIC_BYTES + AUDIO_HDR_VERSION_BYTES + \
                            AUDIO_HDR_FLAGS_BYTES + AUDIO_HDR_SEQ_BYTES +   \
                            AUDIO_HDR_CAPTURED_MS_BYTES)
static_assert(AUDIO_HEADER_BYTES == 12,
              "AUDIO_HEADER_BYTES must stay in sync with udpSendTask() byte packing");

// ---- Logging ---------------------------------------------------------------
#define LOG_BAUD 115200
extern volatile uint8_t gSerialLogLevel;
inline void evdLogPrintf(char level, const char *fmt, ...);
#define LOGI(fmt, ...) do { if (gSerialLogLevel >= 3) evdLogPrintf('I', fmt, ##__VA_ARGS__); } while (0)
#define LOGW(fmt, ...) do { if (gSerialLogLevel >= 2) evdLogPrintf('W', fmt, ##__VA_ARGS__); } while (0)
#define LOGE(fmt, ...) do { if (gSerialLogLevel >= 1) evdLogPrintf('E', fmt, ##__VA_ARGS__); } while (0)

// ---- UDP discovery ---------------------------------------------------------
#define DISCOVERY_PORT      4201
#define DISCOVERY_MAGIC_REQ "ENKELVOUDP/1 DISCOVER"
#define DISCOVERY_MAGIC_RPY "ENKELVOUDP/1 SERVER"

// ---- Misc ------------------------------------------------------------------
static const char *MAIN_ZONE_ID          = "main";
static const unsigned long NVM_SAVE_DELAY_MS       = 5000;
static const unsigned long PLAYER_STALE_TIMEOUT_MS = 70000;

// ---- Shared POD structs ----------------------------------------------------
struct RawChunk {
  uint8_t  data[I2S_READ_CHUNK_BYTES];
  uint32_t len;
  uint32_t captured_ms;
};

struct OpusPacket {
  uint8_t  data[OPUS_MAX_PACKET_BYTES];
  int      len;
  uint32_t captured_ms;   // stamped on the CDR - a DIFFERENT clock domain
  uint32_t rx_ms;         // [latency-clock-domain] stamped here, on arrival
  uint32_t seq;
};

// [core-split-encode-frame] One fully pre-processed PCM frame travelling
// from audioProcTask (core 1) to audioEncodeTask (core 0). pcm holds up to
// 960 samples × 2 ch = 1920 int16 (max is 48 kHz / 20 ms). `samples` carries
// the actual frame size so the encode task knows whether the frame came from
// before or after a rate change (480 vs 960) and drops stale ones.
struct EncodeFrame {
  int16_t  pcm[OPUS_SAMPLE_RATE_48K / (1000 / OPUS_FRAME_MS) * CHANNELS];
  uint32_t captured_ms;
  uint32_t seq;
  uint16_t samples;
};

struct Subscriber {
  String   ip;
  String   name;
  unsigned long lastSeenMs = 0;   // [subscriber-init] was uninitialised;
                                  // any pre-heartbeat read was UB
  uint8_t  consecutiveSendFailures = 0;
  int  declaredAudioProtocolVersion   = -1;
  int  negotiatedAudioProtocolVersion = 0;
  bool audioCompatible                = false;
  bool hasCompletedClockSync          = false;
  // [provisional-classification] True only while this slot was created by
  // handleClockSyncRequests()'s sync-before-heartbeat path and has not yet
  // been upgraded by a real /api/player/register heartbeat. Cleared on the
  // first real registration. Used by udpSendTask() to distinguish a
  // transient handshake from a genuinely old/incompatible firmware.
  bool provisional                    = false;
  // [sub-stall-cooldown] millis() until which this slot must NOT be sent to
  // again after a failed send. 0 = no cooldown. See udpSendTask() in
  // EVDUDP.h: retrying a node whose ARP entry is incomplete costs the pacer
  // a full ARP timeout (~2 s) PER ATTEMPT, which is what makes every other
  // node stutter when one node is switched off at the wall.
  uint32_t cooldownUntilMs            = 0;
};

struct PlayerNode {
  String name;
  String ip;
  String version;
  unsigned long lastSeenMs;
  int    declaredAudioProtocolVersion   = -1;
  int    negotiatedAudioProtocolVersion = 0;
  bool   audioCompatible                = false;
  String audioCompatReason              = "no_protocol_declared";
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

// ---- Forward declarations --------------------------------------------------
// [inline-forward-decls] Every symbol below is DEFINED `inline` in one of
// the .h files further down this TU. C++ requires the inline specifier on
// the FIRST declaration in the translation unit; a non-inline declaration
// followed by an inline definition is ill-formed (gcc warns, clang errors
// under -Werror=undefined-inline). Single-TU sketches work today only
// because the compiler happens to tolerate the ordering; the moment a .h
// is split into its own .cpp the declarations in this file and the
// definitions in that file link-mismatch. Mark them inline here so the
// sketch is safely multi-TU.
inline void loadZonesFromNVS();
inline void configureQuietFilters();
inline void applyQuietFilter(int16_t *buf, uint32_t frames);
inline void broadcastNodeConfig();
inline void sendZoneConfigToIp(const String &ip, int zvol, bool zmute);
inline void updateNodePerf(const String &ip, uint32_t latencyMs, uint32_t queueDepth,
                           uint32_t target, uint16_t rebuffers, unsigned long now);
inline std::vector<Zone>      snapshotZones();
inline std::vector<NodePerf>  snapshotPerf();
inline void handleZonesCreate(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
inline void handleZonesDelete(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
inline void handleZonesMove  (AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
inline void handleZonesConfig(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
inline void handleZonesRemoveNode(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);

inline void udpSendTask(void *param);
inline void setup_udp_transport();
inline void sendCtrlToSubscriber(const String &ip, const String &json);
inline void handleNodeStats(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
inline void handleClockSyncRequests();

// ============================================================================
//  Remaining headers
// ============================================================================
#include "EVDState.h"
#include "EVDHelpers.h"
#include "EVDEq.h"
// [ctr-link] Framing + the CTR side of the CDR link. Must precede EVDEqApi /
// EVDPlayers / EVDWiFi because those mark g_linkCfgDirty when settings change.
#include "EVDLink.h"
#include "EVDLinkCtr.h"
#include "EVDEqApi.h"
#include "EVDWiFi.h"
#include "EVDUDP.h"
#include "EVDAudio.h"
// [ctr-usb-kept] The UAC device stays on this board (its USB port is here);
// the PCM it produces is forwarded to the coder over the link.
#include "EVDUsb.h"
#include "EVDDLNA.h"
#include "EVDZones.h"
#include "EVDPlayers.h"
#include "EVDPeers.h"
#include "EVDRoutes.h"
#include "EVDMain.h"







