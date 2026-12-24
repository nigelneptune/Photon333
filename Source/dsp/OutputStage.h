#pragma once
#include "DspCore.h"
#include <vector>

namespace Photon::dsp
{
/** Base-rate output stage: Output Boost -> Haas-safe micro width -> safety ceiling.
    All buffers are allocated in prepare(); process() is allocation- and lock-free.

    Width works on the side signal only: it opens up whatever stereo is already there and
    adds a high-passed, phase-rotated copy of the middle with opposite signs. The rotation
    (all-pass at 60 Hz + 0.3 ms) keeps the two sides equally loud on every bass note. L + R never
    changes, so the mono fold-down is untouched and the bass stays centred. At 0 % the
    width of the input stays as it is.

    Last of all, the side signal is high-passed (75 Hz, 12 dB/oct), so whatever the voice and
    the effects do, the low bass is the same on both sides. Identical inputs stay identical. */
class OutputStage
{
public:
    void prepare (double sampleRate, int /*maxBlock*/)
    {
        fs = (float) sampleRate;
        delay.assign (4096, 0.f);
        widx = 0;
        delaySamples = std::clamp ((int) std::lround (0.0003 * sampleRate), 1, 4000);   // 0.3 ms
        sideHpLp.reset(); sideHpLp.setCutoff (150.f, fs);
        sideHp2.reset();  sideHp2.setCutoff (150.f, fs);
        sideAp.reset();   sideAp.setCutoff (60.f, fs);
        bassLp1.reset();  bassLp1.setCutoff (75.f, fs);
        bassLp2.reset();  bassLp2.setCutoff (75.f, fs);
        relCoef = std::exp (-1.f / (0.120f * fs));                                     // 120 ms release
        boost.setLength ((int) (0.05f * fs)); width.setLength ((int) (0.05f * fs));
        boost.snap (boost.target > 0.f ? boost.target : 1.f); width.snap (width.target);
        gr = 1.f;
    }

    void setTargets (float boostDb, float widthPct, bool limiter) noexcept
    {
        boost.set (dbToGain (boostDb));
        width.set (std::clamp (widthPct, 0.f, 100.f) * 0.01f);
        limiterOn = limiter;
    }

    /** Stereo in (identical channels while the patch is mono) -> L/R (R may be nullptr for a mono bus). */
    void process (const float* inL, const float* inR, float* L, float* R, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            const float b = boost.next(), ml = inL[i] * b, mr = inR[i] * b, m = 0.5f * (ml + mr);

            delay[(size_t) widx] = m;
            int ridx = widx - delaySamples; if (ridx < 0) ridx += (int) delay.size();
            widx = (widx + 1) & ((int) delay.size() - 1);              // size is a power of two
            const float d = delay[(size_t) ridx];
            float hp = d - sideHpLp.process (d);                         // keep lows mono
            hp -= sideHp2.process (hp);
            hp = 2.f * sideAp.process (hp) - hp;
            const float w = width.next();
            float s = 0.5f * (ml - mr);
            s += w * (1.0f * hp + 0.6f * s);
            s -= bassLp1.process (s);
            s -= bassLp2.process (s);

            float l = m + s, r = m - s;

            if (limiterOn)
            {
                const float peak = std::max (std::abs (l), std::abs (r));
                const float want = peak > kCeiling ? kCeiling / peak : 1.f;
                gr = want < gr ? want : want + (gr - want) * relCoef;    // instant attack, smooth release
                l *= gr; r *= gr;
                l = std::clamp (l, -kCeiling, kCeiling);
                r = std::clamp (r, -kCeiling, kCeiling);
            }
            else
            {
                gr = 1.f;
            }

            if (! isSane (l) || ! isSane (r)) { l = r = 0.f; std::fill (delay.begin(), delay.end(), 0.f); sideHpLp.reset(); sideHp2.reset(); sideAp.reset(); bassLp1.reset(); bassLp2.reset(); }

            if (R != nullptr) { L[i] = l; R[i] = r; }
            else              { L[i] = 0.5f * (l + r); }
        }
    }

    float getGainReductionDb() const noexcept { return 20.f * std::log10 (std::max (1.0e-4f, gr)); }

    // Safety net only: factory presets are calibrated to peak at or below -6 dBFS at 0 dB
    // boost (checked in CI), so the limiter never shapes the normal sound. It is there
    // for runaway resonance / +12 dB boost accidents, and sits 1 dB under full scale to
    // leave room for inter-sample peaks.
    static constexpr float kCeiling = 0.891f;   // -1.0 dBFS

private:
    float fs = 44100.f;
    std::vector<float> delay;
    int widx = 0, delaySamples = 40;
    OnePoleLP sideHpLp, sideHp2, sideAp, bassLp1, bassLp2;
    Smooth boost, width;
    float relCoef = 0.999f, gr = 1.f;
    bool limiterOn = true;
};
}
