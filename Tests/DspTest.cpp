// Headless DSP torture test: renders the voice at 44.1 / 48 / 96 kHz (x4 oversampled)
// through worst-case settings and fails on NaN/Inf, runaway level or denormal stalls.
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/Voice.h"
#include "seq/Syx777.h"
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

        VoiceParams rich = base;     // v0.1.1: drift + long release
        rich.drift = 1.f; rich.releaseMs = 3000.f; rich.oscBLevel = 1.f;
        ok &= run (sr, "full drift + 3 s release", rich, pk, rms);
    }

    // ---- v0.1.2 behaviour checks -----------------------------------------------------
    {
        const double fs = 48000.0 * 4.0;
        const int win = (int) (fs * 0.002);                     // 2 ms analysis windows
        auto rmsDb = [] (const std::vector<float>& b)
        {
            double s = 0; for (float x : b) s += (double) x * x;
            return 10.0 * std::log10 (s / (double) b.size() + 1e-20);
        };

        // (a) release tail: exponential, never a hard cliff (no >15 dB drop in 2 ms; a hard gate cut is >40 dB while audible)
        for (int mode = 0; mode < 2; ++mode)
        {
            VoiceParams p; p.envMode = mode; p.releaseMs = 10.f; p.mainDecayMs = 200.f;
            Voice v; v.prepare (fs); v.setParams (p);
            std::vector<float> b ((size_t) win);
            v.noteOn (36, false, false);
            for (int i = 0; i < 60; ++i) v.render (b.data(), win);           // 120 ms gated
            v.noteOff();
            double prev = 0; bool first = true, cliff = false; double worst = 0;
            for (int i = 0; i < 400; ++i)
            {
                v.render (b.data(), win);
                const double db = rmsDb (b);
                if (! first && prev > -70.0) { worst = std::max (worst, prev - db); cliff |= (prev - db) > 15.0; }
                prev = db; first = false;
            }
            std::printf ("%s release tail (%s): worst 2 ms drop %.1f dB\n", cliff ? "FAIL" : "ok  ",
                         mode == 0 ? "303 Classic" : "777 Blip", worst);
            ok &= ! cliff;
        }

        // (b) slid / legato note must not retrigger the filter envelope or VCA
        {
            VoiceParams p; p.envMode = 0; p.fenvAmtOct = 5.f; p.fenvDecayMs = 200.f; p.res = 0.7f; p.overdrive = 0.6f;
            Voice v; v.prepare (fs); v.setParams (p);
            std::vector<float> b ((size_t) win);
            v.noteOn (36, true, false);
            for (int i = 0; i < 150; ++i) v.render (b.data(), win);         // 300 ms: envelope has decayed
            const double before = rmsDb (b);
            v.noteOn (38, false, true);                                     // slide while gate held
            double after = -200;
            for (int i = 0; i < 15; ++i) { v.render (b.data(), win); after = std::max (after, rmsDb (b)); }
            const bool fine = after - before < 4.0;
            std::printf ("%s legato slide: level before %.1f dB, max after %.1f dB (no re-pluck)\n",
                         fine ? "ok  " : "FAIL", before, after);
            ok &= fine;
        }
    }

    // ---- FR-777 built-in bank (decoded from the legacy SysEx dump) ----------------
    {
        using namespace Photon::syx777;
        const uint8_t* bank = builtInBank();
        int withNotes = 0;
        for (int p = 0; p < kBuiltInPatterns; ++p) withNotes += hasNotes (bank + p * kPatternBytes) ? 1 : 0;
        const auto s0 = decodeStep (bank, 0);
        const bool bankOk = withNotes == 256 && s0.pitch == 26 && s0.gate && s0.accent;
        std::printf ("777 bank: %d/256 patterns with notes, P1 S1 pitch %d gate %d accent %d  %s\n",
                     withNotes, s0.pitch, (int) s0.gate, (int) s0.accent, bankOk ? "OK" : "FAIL");
        ok &= bankOk;

        // a malformed file must fail gracefully, never crash
        const uint8_t junk[] = { 0xF0, 0x07, 0x00, 0x77, 0x00, 0x10, 0xF7 };
        const auto r = parse (junk, sizeof (junk));
        std::printf ("malformed syx -> kind %d: %s\n", (int) r.kind, r.message.toRawUTF8());
        ok &= r.kind == DumpResult::Invalid;
    }
    std::printf (ok ? "\nALL DSP CHECKS PASSED\n" : "\nDSP CHECKS FAILED\n");
    return ok ? 0 : 1;
}
