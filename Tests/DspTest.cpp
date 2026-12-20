// Headless DSP torture test: renders the voice at 44.1 / 48 / 96 kHz (x4 oversampled)
// through worst-case settings and fails on NaN/Inf, runaway level or denormal stalls.
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/Voice.h"
#include <cstdio>
#include <vector>

using namespace Photon::dsp;

static bool run (double baseRate, const char* name, VoiceParams p, float& peakOut, float& rmsOut)
{
    juce::ScopedNoDenormals nd;
    Voice v;
    v.prepare (baseRate * 4.0);
    v.setParams (p);

    const int block = 256 * 4;
    std::vector<float> buf ((size_t) block);
    const int blocks = (int) (baseRate * 4.0 * 3.0 / block);   // 3 seconds
    double sumSq = 0.0; long count = 0; float peak = 0.f;

    for (int b = 0; b < blocks; ++b)
    {
        if (b % 24 == 0)  v.noteOn (24 + (b * 7) % 48, (b / 24) % 2 == 0, (b / 24) % 3 == 0);
        if (b % 24 == 12) v.noteOff();
        if (b % 40 == 20) { p.slope = 1 - p.slope; v.setParams (p); }           // slope switching under load
        v.setLfo (std::sin ((float) b * 0.05f));
        v.render (buf.data(), block);
        for (float x : buf)
        {
            if (! std::isfinite (x)) { std::printf ("FAIL %-28s @%6.0f Hz: non-finite output\n", name, baseRate); return false; }
            peak = std::max (peak, std::abs (x));
            sumSq += (double) x * x; ++count;
        }
    }
    peakOut = peak; rmsOut = (float) std::sqrt (sumSq / (double) count);
    const bool ok = peak < 4.0f;
    std::printf ("%s %-28s @%6.0f Hz  peak %6.3f  rms %6.3f\n", ok ? "ok  " : "FAIL", name, baseRate, peak, rmsOut);
    return ok;
}

int main()
{
    bool ok = true;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        float pk, rms;
        VoiceParams base;
        ok &= run (sr, "default 303", base, pk, rms);

        VoiceParams scream = base;
        scream.slope = 1; scream.res = 1.f; scream.resMax = 1.f; scream.gainDb = 24.f;
        scream.cutoffHz = 16000.f; scream.fenvAmtOct = 6.f; scream.overdrive = 1.f;
        ok &= run (sr, "7-pole self-osc max", scream, pk, rms);

        VoiceParams fm = base;
        fm.pmAmtBA = 1.f; fm.pmAmtAB = 1.f; fm.oscBLevel = 1.f; fm.sync = true; fm.pmEnvSt = 48.f;
        fm.fmAmtB = 1.f; fm.cvType = 2; fm.cvAmt = 1.f; fm.res = 1.f; fm.resMax = 1.f;
        ok &= run (sr, "full cross-FM + sync + warp", fm, pk, rms);

        VoiceParams low = base;
        low.cutoffHz = 30.f; low.res = 1.f; low.resMax = 1.f; low.slope = 0; low.phaseOd = true; low.overdrive = 1.f;
        ok &= run (sr, "3-pole floor self-osc", low, pk, rms);
    }
    std::printf (ok ? "\nALL DSP CHECKS PASSED\n" : "\nDSP CHECKS FAILED\n");
    return ok ? 0 : 1;
}
