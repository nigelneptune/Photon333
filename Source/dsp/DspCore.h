#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <bit>

// ============================================================================
//  Small, allocation-free DSP building blocks. Everything here is header-only,
//  branch-light and safe to call per-sample on the audio thread.
// ============================================================================
namespace Photon::dsp
{
inline constexpr float kPi    = 3.14159265358979f;
inline constexpr float kTwoPi = 6.28318530717959f;

inline bool isSane (float x) noexcept { return std::isfinite (x) && std::abs (x) < 1.0e6f; }

inline float fastTanh (float x) noexcept
{
    // Pade 7/6 — accurate to ~1e-4 over |x| < 4.97, clamped beyond.
    x = std::clamp (x, -4.97f, 4.97f);
    const float x2 = x * x;
    return x * (135135.f + x2 * (17325.f + x2 * (378.f + x2)))
             / (135135.f + x2 * (62370.f + x2 * (3150.f + x2 * 28.f)));
}

/** 2^x, accurate to about 2e-7 relative (well under 0.001 cent), several times faster
    than std::exp2. Used for pitch and cutoff, which need it every oversampled sample. */
inline float fastExp2 (float x) noexcept
{
    x = std::clamp (x, -120.f, 120.f);
    const int   i = (int) std::floor (x + 0.5f);
    const float f = (x - (float) i) * 0.69314718f;          // |f| <= 0.3466
    const float e = 1.f + f * (1.f + f * (0.5f + f * (1.6666667e-1f + f * (4.1666668e-2f
                        + f * (8.3333333e-3f + f * 1.3888889e-3f)))));
    return e * std::bit_cast<float> ((uint32_t) (i + 127) << 23);
}

/** tan(x) for 0 <= x <= 1.33 rad (the filter's whole range), relative error < 2e-4. */
inline float fastTan (float x) noexcept
{
    const float x2 = x * x;
    return x * (945.f + x2 * (-105.f + x2)) / (945.f + x2 * (-420.f + 15.f * x2));
}

inline float semiToRatio (float st) noexcept { return std::exp2 (st * (1.f / 12.f)); }
inline float dbToGain (float db) noexcept    { return std::pow (10.f, db * 0.05f); }

/** One-pole coefficient for a time constant (seconds) at sample rate fs. */
inline float tauCoef (float tauSec, float fs) noexcept
{
    return 1.f - std::exp (-1.f / std::max (tauSec * fs, 1.0e-3f));
}

/** Per-sample multiplier for an exponential decay reaching -60 dB in `t60` seconds. */
inline float decayMul (float t60, float fs) noexcept
{
    return std::exp (-6.907755f / std::max (t60 * fs, 1.f));
}

/** Two-sample polynomial BLEP residual (Välimäki). t = phase [0,1), dt = phase increment. */
inline float polyBlep (float t, float dt) noexcept
{
    if (t < dt)       { t /= dt;               return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt;    return t * t + t + t + 1.f; }
    return 0.f;
}

/** Linear smoother working in whatever domain it is fed (we feed octaves for cutoff). */
struct Smooth
{
    float cur = 0.f, target = 0.f, step = 0.f; int left = 0, len = 1;
    void setLength (int samples) noexcept           { len = std::max (1, samples); }
    void snap (float v) noexcept                     { cur = target = v; left = 0; step = 0.f; }
    void set (float v) noexcept
    {
        if (v == target) return;
        target = v; left = len; step = (target - cur) / (float) len;
    }
    bool moving() const noexcept { return left > 0; }
    bool isZero() const noexcept { return left == 0 && cur == 0.f; }
    void finish() noexcept       { cur = target; left = 0; }
    float next() noexcept
    {
        if (left > 0) { cur += step; if (--left == 0) cur = target; }
        return cur;
    }
};

struct OnePoleLP
{
    float z = 0.f, a = 0.f;
    void setCutoff (float hz, float fs) noexcept { a = 1.f - std::exp (-kTwoPi * hz / fs); }
    float process (float x) noexcept             { z += a * (x - z); return z; }
    void reset() noexcept                        { z = 0.f; }
};

struct DcBlocker
{
    float x1 = 0.f, y1 = 0.f, r = 0.9995f;
    void prepare (float hz, float fs) noexcept { r = std::exp (-kTwoPi * hz / fs); }
    float process (float x) noexcept
    {
        const float y = x - x1 + r * y1;
        x1 = x; y1 = y;
        return y;
    }
    void reset() noexcept { x1 = y1 = 0.f; }
};

/** TPT state-variable filter (Zavalishin) — used for the output HPF. */
struct SvfHP
{
    float g = 0.f, k = 1.41421356f, a1 = 0.f, a2 = 0.f, a3 = 0.f, ic1 = 0.f, ic2 = 0.f;
    void set (float hz, float fs) noexcept
    {
        g = std::tan (kPi * std::min (hz, 0.45f * fs) / fs);
        a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float process (float x) noexcept
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
        return x - k * v1 - v2;
    }
    void reset() noexcept { ic1 = ic2 = 0.f; }
};

/** xorshift32 — deterministic, lock/alloc free RNG for noise and probability. */
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    uint32_t nextU() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float bipolar() noexcept  { return (float) (int32_t) nextU() * (1.f / 2147483648.f); }
    float unipolar() noexcept { return (float) (nextU() >> 8) * (1.f / 16777216.f); }
};

// ============================================================================
//  Zero-delay-feedback cascade of N identical TPT one-pole lowpass stages with
//  a global resonance loop, solved implicitly per sample (Zavalishin, "The Art
//  of VA Filter Design", ch. 5). N = 3 -> 18 dB/oct, N = 7 -> 42 dB/oct.
//
//  Theory used for calibration (N identical poles, loop gain k):
//    * resonance frequency     w_r  = w_c * tan(pi / N)
//    * self-oscillation at     k_c  = 1 / cos(pi / N)^N
//          N = 3:  tan = 1.732, k_c = 8.000
//          N = 7:  tan = 0.4816, k_c = 2.0765
//  We place each stage at  fc / tan(pi/N)  so the resonant peak lands exactly
//  on the Cutoff knob in both slopes, which keeps the 3/7 switch in tune.
// ============================================================================
template <int N>
struct ZdfCascade
{
    static constexpr float kTanPiN = (N == 3) ? 1.7320508f : 0.48157562f;
    static constexpr float kCrit   = (N == 3) ? 8.0f       : 2.0765214f;

    float s[N] {};

    void reset() noexcept { for (auto& v : s) v = 0.f; }

    /** fc = desired resonant-peak frequency, res01 = 0..~1.05 normalised loop gain.
        makeup = pass-band compensation per unit of normalised loop gain (same for 3 and 7 poles). */
    float process (float x, float fc, float res01, float fs, float makeup) noexcept
    {
        const float stageHz = std::min (fc / kTanPiN, 0.42f * fs);
        const float g = fastTan (kPi * stageHz / fs);
        const float G = g / (1.f + g);
        const float inv = 1.f / (1.f + g);
        const float k = res01 * kCrit;

        // Accumulate the instantaneous response of the cascade: y = G^N u + S
        float S = 0.f, GN = 1.f;
        for (int i = 0; i < N; ++i) { S = S * G + s[i] * inv; GN *= G; }

        float u = (x - k * S) / (1.f + k * GN);
        u = fastTanh (u);                        // ladder input-stage saturation bounds self-osc

        float y = u;
        for (int i = 0; i < N; ++i)
        {
            const float v = (y - s[i]) * G;
            y = v + s[i];
            s[i] = std::clamp (y + v, -6.f, 6.f); // hard guard: states can never run away
        }

        // Partial pass-band gain compensation keeps the classic "bass drop" with rising
        // resonance while stopping the patch from vanishing. Scaled by the *normalised*
        // loop gain, so 3- and 7-pole get the same gentle (<= +6 dB) make-up instead of the
        // old k-proportional boost that hit +11 dB on the 3-pole.
        return y * (1.f + makeup * res01);
    }

    bool sane() const noexcept
    {
        for (auto v : s) if (! isSane (v)) return false;
        return true;
    }
};
} // namespace Photon::dsp
