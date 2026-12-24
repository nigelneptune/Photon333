#pragma once
#include "DspCore.h"
#include <vector>

// ============================================================================
//  v0.1.3 effects: six behavioural distortion models, a chorus and a phaser.
//  Every stage fades in and out over a few milliseconds and does no work at all
//  once it is off and faded, so a bypassed effect costs nothing.
//  Buffers are allocated in prepare() only.
// ============================================================================
namespace Photon::dsp
{
struct PedalParams
{
    bool  on = false;
    int   type = 0;
    float drive = 0.35f, tone = 0.65f, mix = 1.f, trimDb = 0.f;
    bool operator== (const PedalParams&) const = default;
};

/** Distortion pack. Runs inside the voice at the oversampled rate, after the VCA and
    before the Volume knob, so Volume never changes the amount of dirt. */
class Pedal
{
public:
    enum Type { WarmDrive, DiodeClip, HardFuzz, ScoopMetal, WaveFold, BitEdge, kNumTypes };

    void prepare (float rate) noexcept
    {
        fs = rate;
        const int fade = (int) (0.006f * fs);
        wet.setLength (fade); drv.setLength (2 * fade); trim.setLength (2 * fade);
        splitLp.setCutoff (240.f, fs);
        tightLp.setCutoff (110.f, fs);
        dcb.prepare (12.f, fs);
        const float g = fastTan (kPi * 720.f / fs);
        bpA1 = 1.f / (1.f + g * (g + kBpK)); bpA2 = g * bpA1; bpA3 = g * bpA2;
        applyTone();
        reset();
    }

    void reset() noexcept
    {
        cur = p.type;
        clear();
        wet.snap (p.on ? p.mix : 0.f);
        drv.snap (p.drive);
        trim.snap (dbToGain (p.trimDb));
    }

    void setParams (const PedalParams& np) noexcept
    {
        const bool toneChanged = np.tone != p.tone;
        p = np;
        p.type = std::clamp (p.type, 0, (int) kNumTypes - 1);
        if (toneChanged) applyTone();
        drv.set (p.drive);
        trim.set (dbToGain (p.trimDb));
        wet.set (p.on && p.type == cur ? p.mix : 0.f);       // a type change fades out first
    }

    bool active() const noexcept { return p.on || ! wet.isZero(); }

    float process (float x) noexcept
    {
        if (wet.isZero())
        {
            if (! p.on || p.mix <= 0.f) return x;
            if (cur != p.type) { cur = p.type; clear(); }
            wet.set (p.mix);
        }
        const float w = wet.next(), d = drv.next(), d2 = d * d;
        float y = 0.f, makeup = 1.f;

        switch (cur)
        {
            case WarmDrive:        // op-amp overdrive: the lows stay clean, the mids push into a soft knee
            {
                const float hp = x - splitLp.process (x);
                y = 0.55f * x + 0.7f * fastTanh (hp * (1.5f + 32.f * d2));
                makeup = 0.8f;
                break;
            }
            case DiodeClip:        // unequal diode strings: exponential knees at different heights
            {
                const float z = x * (1.5f + 45.f * d2);
                y = z >= 0.f ? 1.f - fastExp2 (-1.442695f * z) : -0.62f * (1.f - fastExp2 (2.327f * z));
                makeup = 0.85f;
                break;
            }
            case HardFuzz:         // hard, slightly lopsided rails with a small rounded edge
            {
                const float z = (x - 0.6f * tightLp.process (x)) * (2.f + 70.f * d2);
                y = std::clamp (z, -0.8f, 0.95f) * 0.85f + 0.15f * fastTanh (z);
                makeup = 0.65f;
                break;
            }
            case ScoopMetal:       // two high-gain stages, scooped mids, clean low-end thump underneath
            {
                const float low = tightLp.process (x);
                const float s1  = fastTanh ((x - low) * (4.f + 160.f * d2));
                const float s2  = fastTanh (2.5f * s1);
                y = s2 - 0.78f * midBand (s2) + 0.6f * low;
                makeup = 0.65f;
                break;
            }
            case WaveFold:         // sine folder: harmonics climb with level, so accents open it up
                y = std::sin (x * (1.6f + 9.f * d2));
                makeup = 0.75f;
                break;
            default:               // BitEdge: sample-hold and coarse quantiser
            {
                holdPhase += 30000.f * fastExp2 (-4.f * d) / fs;
                if (holdPhase >= 1.f) { holdPhase -= std::floor (holdPhase); held = x; }
                const float q = fastExp2 (-(9.f - 6.5f * d));
                y = q * std::floor (held / q + 0.5f);
                break;
            }
        }

        y = dcb.process (toneLp.process (y)) * makeup * trim.next();
        return x + w * (y - x);
    }

    void clear() noexcept
    {
        splitLp.reset(); tightLp.reset(); toneLp.reset(); dcb.reset();
        bp1 = bp2 = held = holdPhase = 0.f;
    }

private:
    static constexpr float kBpK = 0.9f;

    void applyTone() noexcept { toneLp.setCutoff (std::min (500.f * fastExp2 (p.tone * 5.3f), 0.4f * fs), fs); }

    float midBand (float x) noexcept
    {
        const float v3 = x - bp2;
        const float v1 = bpA1 * bp1 + bpA2 * v3;
        const float v2 = bp2 + bpA2 * bp1 + bpA3 * v3;
        bp1 = 2.f * v1 - bp1; bp2 = 2.f * v2 - bp2;
        return kBpK * v1;                                    // unity gain at the centre frequency
    }

    PedalParams p;
    float fs = 176400.f;
    int cur = 0;
    Smooth wet, drv, trim;
    OnePoleLP splitLp, tightLp, toneLp;
    DcBlocker dcb;
    float bpA1 = 0.f, bpA2 = 0.f, bpA3 = 0.f, bp1 = 0.f, bp2 = 0.f;
    float held = 0.f, holdPhase = 0.f;
};

/** Smooth parabolic sine-like LFO, phase in [0,1). */
inline float softSine (float ph) noexcept
{
    const float x = 2.f * (ph - std::floor (ph)) - 1.f;
    return 4.f * x * (1.f - std::abs (x));
}

struct PhaserParams
{
    bool on = false;
    float rateHz = 0.4f, depth = 0.7f, feedback = 0.35f, mix = 0.7f;
};

/** Six first-order all-pass stages with feedback per side, base rate. The two sides sweep
    at different points of the same LFO, so the notches move across the stereo field. */
class Phaser
{
public:
    void prepare (float rate) noexcept
    {
        fs = rate;
        wet.setLength ((int) (0.012f * fs));
        reset();
    }
    void reset() noexcept
    {
        for (int c = 0; c < 2; ++c) { side[c] = {}; side[c].a = target (c); }
        countdown = 0; dirty = false;
        wet.snap (p.on ? p.mix : 0.f);
    }

    void setParams (const PhaserParams& np) noexcept { p = np; wet.set (p.on ? p.mix : 0.f); }

    void process (float* L, float* R, int n) noexcept
    {
        if (wet.isZero())
        {
            if (dirty) reset();
            return;
        }
        dirty = true;
        const float fb = 0.8f * std::clamp (p.feedback, 0.f, 1.f), inGain = 1.f - 0.45f * fb;
        for (int i = 0; i < n; ++i)
        {
            if (--countdown <= 0)
            {
                countdown = kCtl;
                phase += p.rateHz * (float) kCtl / fs;
                phase -= std::floor (phase);
                for (int c = 0; c < 2; ++c) side[c].step = (target (c) - side[c].a) / (float) kCtl;
            }
            const float w = 0.5f * wet.next();
            const float dl = side[0].tick (L[i], inGain, fb, w);
            const float dr = side[1].tick (R[i], inGain, fb, w);
            const float makeup = 1.f + 0.3f * w;                 // the notches take some level away
            L[i] = (L[i] + dl) * makeup;
            R[i] = (R[i] + dr) * makeup;
        }
    }

private:
    static constexpr int kCtl = 16;
    static constexpr float kSideOffset = 0.35f;              // LFO cycles between left and right

    struct Side
    {
        float z[6] {}, last = 0.f, a = 0.f, step = 0.f;
        /** Returns what the effect adds to x. */
        float tick (float x, float inGain, float fb, float w) noexcept
        {
            a += step;
            float y = x * inGain + fb * last;
            for (auto& s : z) { const float o = a * y + s; s = y - a * o; y = o; }
            last = isSane (y) ? y : 0.f;
            return w * (last - x);
        }
    };

    float target (int c) const noexcept
    {
        const float sweep = 0.5f + 0.5f * softSine (phase + (float) c * kSideOffset);
        const float hz = std::min (280.f * fastExp2 (sweep * p.depth * 3.8f), 0.4f * fs);
        const float g = fastTan (kPi * hz / fs);
        return (g - 1.f) / (g + 1.f);
    }
    PhaserParams p;
    Side side[2];
    float fs = 44100.f, phase = 0.f;
    int countdown = 0;
    bool dirty = false;
    Smooth wet;
};

struct ChorusParams
{
    bool on = false;
    int style = 0;
    float rateHz = 0.6f, depth = 0.5f, mix = 0.5f;
};

/** Stereo in, stereo out. The wet path is high-passed so the low end stays solid and centred. */
class Chorus
{
public:
    enum Style { Classic, Ensemble, Wide, Tight, kNumStyles };

    void prepare (float rate)
    {
        fs = rate;
        size_t len = 1;
        while ((float) len < 0.05f * fs) len <<= 1;
        bufL.assign (len, 0.f); bufR.assign (len, 0.f);
        mask = (int) len - 1;
        wet.setLength ((int) (0.012f * fs)); depth.setLength ((int) (0.05f * fs));
        hpL.setCutoff (110.f, fs); hpR.setCutoff (110.f, fs);
        reset();
    }

    void reset() noexcept
    {
        clear();
        cur = p.style;
        wet.snap (p.on ? p.mix : 0.f); depth.snap (p.depth);
    }

    void setParams (const ChorusParams& np) noexcept
    {
        p = np;
        p.style = std::clamp (p.style, 0, (int) kNumStyles - 1);
        depth.set (p.depth);
        wet.set (p.on && p.style == cur ? p.mix : 0.f);
    }

    /** Works in place. Does nothing at all while the effect is off. */
    void process (float* L, float* R, int n) noexcept
    {
        struct Voicing { float baseMs, depthMs, phaseR, phase3, feedback; bool sideOnly; };
        static constexpr Voicing voicings[kNumStyles] {
            { 7.0f, 2.8f, 0.50f, -1.f,  0.0f,  false },      // Classic: two taps in anti-phase
            { 11.f, 3.6f, 0.33f, 0.66f, 0.0f,  false },      // Ensemble: three taps
            { 14.f, 3.2f, 0.25f, -1.f,  0.0f,  true  },      // Wide: side-only, folds to dry in mono
            { 1.8f, 1.4f, 0.50f, -1.f,  0.45f, false } };    // Tight: short and metallic

        if (wet.isZero() && p.on && p.mix > 0.f)
        {
            if (cur != p.style) { cur = p.style; clear(); }
            wet.set (p.mix);
        }
        if (wet.isZero())
        {
            if (dirty) clear();
            return;
        }
        dirty = true;
        const float msToSmp = fs * 0.001f, inc = p.rateHz / fs;
        const float inGain = 1.f - 0.8f * voicings[cur].feedback;       // keeps the resonant peaks of Tight in check

        for (int i = 0; i < n; ++i)
        {
            const auto& v = voicings[cur];
            const float w = wet.next(), dep = depth.next() * v.depthMs;
            phase += inc; if (phase >= 1.f) phase -= 1.f;

            bufL[(size_t) pos] = inGain * L[i] + v.feedback * lastL;
            bufR[(size_t) pos] = inGain * R[i] + v.feedback * lastR;
            const float dl = (v.baseMs + dep * softSine (phase)) * msToSmp;
            const float dr = (v.baseMs + dep * softSine (phase + v.phaseR)) * msToSmp;
            const float dry = 1.f - 0.25f * w;

            if (v.sideOnly)
            {
                // Pure side signal made from the middle, so L + R is always the dry signal.
                float s = 0.5f * (tap (bufL, dl) + tap (bufR, dl) - tap (bufL, dr) - tap (bufR, dr));
                s -= hpL.process (s);
                s *= 0.8f * w;
                L[i] = L[i] * dry + s;
                R[i] = R[i] * dry - s;
            }
            else
            {
                float tl = tap (bufL, dl), tr = tap (bufR, dr);
                lastL = isSane (tl) ? tl : 0.f;
                lastR = isSane (tr) ? tr : 0.f;
                if (v.phase3 >= 0.f)
                {
                    const float d3 = (v.baseMs * 1.15f + dep * softSine (phase + v.phase3)) * msToSmp;
                    const float t3 = 0.5f * (tap (bufL, d3) + tap (bufR, d3));
                    tl = 0.6f * (tl + t3); tr = 0.6f * (tr + t3);
                }
                tl -= hpL.process (tl);
                tr -= hpR.process (tr);
                const float mid = 0.5f * (tl + tr), sd = 0.8f * (tl - tr);     // side pushed out by 4 dB
                L[i] = L[i] * dry + 0.85f * w * (mid + sd);
                R[i] = R[i] * dry + 0.85f * w * (mid - sd);
            }
            pos = (pos + 1) & mask;
        }
    }

private:
    float tap (const std::vector<float>& buf, float delay) const noexcept
    {
        const float d = std::clamp (delay, 1.f, (float) mask - 2.f);
        const int   k = (int) d;
        const float f = d - (float) k;
        const float a = buf[(size_t) ((pos - k) & mask)], b = buf[(size_t) ((pos - k - 1) & mask)];
        return a + f * (b - a);
    }
    void clear() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.f);
        std::fill (bufR.begin(), bufR.end(), 0.f);
        hpL.reset(); hpR.reset(); lastL = lastR = 0.f; dirty = false;
    }
    ChorusParams p;
    float fs = 44100.f, phase = 0.f, lastL = 0.f, lastR = 0.f;
    std::vector<float> bufL, bufR;
    int mask = 0, pos = 0, cur = 0;
    bool dirty = false;
    OnePoleLP hpL, hpR;
    Smooth wet, depth;
};
} // namespace Photon::dsp
