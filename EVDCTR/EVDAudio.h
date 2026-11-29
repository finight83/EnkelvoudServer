#pragma once
// ============================================================================
//  EVDAudio.h (EVDCTR) - the resampler the network path still needs
//
//  On the merged firmware this file was the whole PCM engine. In the split it
//  is deliberately tiny: the CDR owns I2S, rate estimation, quiet mode, the
//  EQ and opus_encode(). What remains here is the *client-side* resampler the
//  DLNA fetch task uses to bring an arbitrary WAV rate down to 48 kHz before
//  the PCM is forwarded to the coder board, plus the two globals that task
//  and the mute fade still touch.
//
//  The ResamplerToOpusRate implementation below is copied verbatim from the
//  merged firmware; it is the same Catmull-Rom core (with the ratio-1.0
//  memcpy fast path) so DLNA audio is bit-identical to before the split.
// ============================================================================
#include "EVDState.h"

// ---- Resampler -------------------------------------------------------------
// Catmull-Rom cubic Hermite (a = -0.5). Uses the two samples straddling the
// interpolation point plus one sample on each side, so four taps total per
// output sample per channel.
//
// [ratio-1-fast-path] The cubic basis at t == 0 reduces to identity
// (am=a1=a2=0, a0=1) — the output IS p0. So when the ratio is exactly 1.0
// the entire per-sample polynomial (and the double-precision position math,
// which is soft-float on the S3 because it only has a single-precision FPU)
// is wasted work. The `process()` method below short-circuits that case with
// a plain memcpy, which is exactly what makes the normal steady state (I2S
// clock ≈ SOURCE_SAMPLE_RATE) cheap again. The cubic math is only paid when
// the input clock is genuinely off, which is when the filter actually matters.
class ResamplerToOpusRate {
public:
  void reset() {
    _pos = 0.0;
    _haveHistory = false;
    _prevL = _prevR = _lastL = _lastR = 0;
  }

  void setRatio(double r) {
    // [ratio-clamp-widened-for-24k]
    // Two-stage pipeline shares this class:
    //   Stage 1 (resampler):            ratio = measured_src_hz / SOURCE_SAMPLE_RATE
    //                                   Bounded to 0.625..1.083 by the 30–52 kHz
    //                                   sanity gate in updateInputRateEstimate();
    //                                   the clamp below is only a hard safety net.
    //   Stage 2 (resamplerContentToOpus): ratio = SOURCE_SAMPLE_RATE / g_opusSampleRate
    //                                   = 1.0  (48 kHz opus)
    //                                   = 2.0  (24 kHz opus)  ← needs headroom.
    // Previous 1.20 ceiling silently clamped 2.0 → 1.20, feeding 40 kHz-equivalent
    // samples into a 24 kHz encoder and overrunning pendingBuf in ~128 ms.
    // Widened to 2.10 (≈ 22.8 kHz floor, ~8 % margin below 24 kHz) so the
    // 24 kHz path passes through unmodified while stage-1's own sanity gate
    // still prevents it from ever asking for anything outside 0.625..1.083.
    if (r < 0.40) r = 0.40;   // ~19.2 kHz source floor
    if (r > 2.10) r = 2.10;   // covers 48k→24k (2.0) with margin
    _ratio = r;
  }
  double ratio() const        { return _ratio; }
  // [opus-sample-rate] Diagnostic only — the actual ratio is set via
  // setRatio(). Uses the runtime global so it always reports the current
  // encoder-rate relationship.
  double nominalRatio() const { return (double)SOURCE_SAMPLE_RATE / (double)g_opusSampleRate; }

  uint32_t process(const int16_t *in, uint32_t inFrames,
                   int16_t *out, uint32_t outCapacityFrames) {
    const double ratio = _ratio;
    uint32_t outCount = 0;

    if (inFrames == 0) return 0;

    // On the very first call, prime both history slots from in[0] so the
    // cubic taps at the very start of the stream do not extrapolate from
    // a zeroed previous buffer.
    if (!_haveHistory) {
      _prevL = _lastL = in[0];
      _prevR = _lastR = in[1];
      _haveHistory = true;
    }

    // Copy only for exact identity at an exact sample boundary. A fractional
    // carried position must still be interpolated even when the ratio returns
    // to 1.0, or re-anchoring here would discard timeline phase.
    if (ratio == 1.0 &&
        _pos == 0.0 &&
        inFrames <= outCapacityFrames) {
      memcpy(out, in, inFrames * 2 * sizeof(int16_t));
      _pos = 0.0;   // explicit re-anchor; the guard above accepted |_pos|<1
      if (inFrames >= 2) {
        _prevL = in[(inFrames - 2) * 2 + 0];
        _prevR = in[(inFrames - 2) * 2 + 1];
      } else {
        _prevL = _lastL; _prevR = _lastR;
      }
      _lastL = in[(inFrames - 1) * 2 + 0];
      _lastR = in[(inFrames - 1) * 2 + 1];
      // _pos already 0.0; nothing to advance.
      return inFrames;
    }

    while (outCount < outCapacityFrames) {
      double srcIndexF = _pos;
      long idx = (long)floor(srcIndexF);
      if (idx >= (long)inFrames - 1) break;

      double frac = srcIndexF - (double)idx;

      int16_t pmL, pmR, p0L, p0R, p1L, p1R, p2L, p2R;
      bool    haveP2 = false;

      if (idx < 0) {
        pmL = _prevL; pmR = _prevR;
        p0L = _lastL; p0R = _lastR;
        p1L = in[0];  p1R = in[1];
        if (inFrames >= 2) { p2L = in[2]; p2R = in[3]; haveP2 = true; }
        else               { p2L = p1L;  p2R = p1R; }
      } else {
        pmL = (idx == 0) ? _lastL : in[(idx - 1) * 2 + 0];
        pmR = (idx == 0) ? _lastR : in[(idx - 1) * 2 + 1];
        p0L = in[ idx      * 2 + 0];
        p0R = in[ idx      * 2 + 1];
        p1L = in[(idx + 1) * 2 + 0];
        p1R = in[(idx + 1) * 2 + 1];
        if ((uint32_t)(idx + 2) < inFrames) {
          p2L = in[(idx + 2) * 2 + 0];
          p2R = in[(idx + 2) * 2 + 1];
          haveP2 = true;
        } else {
          p2L = p1L; p2R = p1R;
        }
      }

      float t  = (float)frac;
      float t2 = t * t;

      float outLf, outRf;
      if (haveP2) {
        // Full Catmull-Rom cubic (4 taps, all data available)
        float t3 = t2 * t;
        float am = -0.5f * t3 +        t2 - 0.5f * t;
        float a0 =  1.5f * t3 - 2.5f * t2              + 1.0f;
        float a1 = -1.5f * t3 +  2.0f * t2 + 0.5f * t;
        float a2 =  0.5f * t3 -  0.5f * t2;
        outLf = am * (float)pmL + a0 * (float)p0L + a1 * (float)p1L + a2 * (float)p2L;
        outRf = am * (float)pmR + a0 * (float)p0R + a1 * (float)p1R + a2 * (float)p2R;
      } else {
        // [quadratic-tail] Last 1-2 samples of this chunk: the true p2 lives
        // in the NEXT chunk which has not arrived yet. Use a 3-point quadratic
        // through (pm, p0, p1) instead of clamping p2 = p1 in the cubic:
        //   q(t) = p0 + t*(p1-pm)/2 + t^2*(p1-2p0+pm)/2
        // It matches the cubic exactly at t=0, t=1, and at t=0's slope, so
        // there is no discontinuity at the chunk boundary. Overshoot is
        // slightly larger than the cubic case; the int16 clamp below bounds it.
        float qa1L = ((float)p1L - (float)pmL) * 0.5f;
        float qa2L = ((float)p1L - 2.0f*(float)p0L + (float)pmL) * 0.5f;
        float qa1R = ((float)p1R - (float)pmR) * 0.5f;
        float qa2R = ((float)p1R - 2.0f*(float)p0R + (float)pmR) * 0.5f;
        outLf = (float)p0L + qa1L * t + qa2L * t2;
        outRf = (float)p0R + qa1R * t + qa2R * t2;
      }

      int32_t outLi = (int32_t)(outLf + (outLf >= 0.0f ? 0.5f : -0.5f));
      int32_t outRi = (int32_t)(outRf + (outRf >= 0.0f ? 0.5f : -0.5f));
      if (outLi >  32767) outLi =  32767;
      if (outLi < -32768) outLi = -32768;
      if (outRi >  32767) outRi =  32767;
      if (outRi < -32768) outRi = -32768;

      out[outCount * 2 + 0] = (int16_t)outLi;
      out[outCount * 2 + 1] = (int16_t)outRi;
      outCount++;
      _pos += ratio;
    }

    // Carry the last two frames into the next call so the cubic taps at
    // the start of the next chunk have real data behind them.
    if (inFrames >= 2) {
      _prevL = in[(inFrames - 2) * 2 + 0];
      _prevR = in[(inFrames - 2) * 2 + 1];
    } else {
      _prevL = _lastL; _prevR = _lastR;
    }
    _lastL = in[(inFrames - 1) * 2 + 0];
    _lastR = in[(inFrames - 1) * 2 + 1];

    _pos -= (double)inFrames;
    return outCount;
  }

private:
  double _pos = 0.0;
  // Initial value only. audioProcessingTask() calls setRatio() at task start
  // with SOURCE_SAMPLE_RATE / g_opusSampleRate, so this is never used at
  // runtime after the first chunk.
  double _ratio = (double)SOURCE_SAMPLE_RATE / (double)OPUS_SAMPLE_RATE_DEFAULT;
  bool   _haveHistory = false;
  int16_t _lastL = 0, _lastR = 0;
  int16_t _prevL = 0, _prevR = 0;
};

inline ResamplerToOpusRate resampler;

// [ctr-unmute-fade] EVDPlayers.h arms the fade on an explicit unmute; the
// fade itself is applied by the CDR (its volume gain), so these are only the
// cross-module flags that keep the API working.
static bool  g_unmuteFadeArmed = false;
static float g_unmuteFadeGain  = 1.0f;
static float g_unmuteFadeStep  = 1.0f / 100.0f;

// [ctr-rate-reset] Set by EVDDLNA.h when it starts/stops a network source.
// The CDR does the actual rate measurement; on this board the flag only tells
// the link PCM task that the next chunk starts a new stream (it does not need
// to act on it today, but the symbol must exist for the DLNA code).
static volatile bool g_rateEstimatorNeedsReset = false;

// No-op stubs kept for the forward declarations in EVDCTR.ino. Quiet mode is
// applied on the coder board; nothing on this board filters PCM any more.
inline void configureQuietFilters() {}
inline void applyQuietFilter(int16_t *, uint32_t) {}
