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

    // ---- v0.1.3 behaviour checks -----------------------------------------------------
    {
        const double fs = 48000.0 * 4.0;
        const int chunk = 64;                                   // 1/3 ms

        // (c) attack: with TIGHT on, every pluck of a low note hits at the same moment, equally hard.
        // The marker is 25 % of the note's peak: from silence the first saw edge is half the height
        // of the later ones, so a 50 % marker would sit right between cycle one and cycle two.
        struct Spread { float ms, db; };
        auto attackSpread = [&] (bool tight)
        {
            VoiceParams p; p.phaseReset = tight; p.releaseMs = 10.f;
            Voice v; v.prepare (fs); v.setParams (p);
            std::vector<float> b ((size_t) (fs * 0.05));
            float loMs = 1e9f, hiMs = 0.f, loDb = 1e9f, hiDb = -1e9f;
            for (int note = 0; note < 24; ++note)
            {
                v.noteOn (33, false, false);
                v.render (b.data(), (int) b.size());
                float peak = 0.f; for (float x : b) peak = std::max (peak, std::abs (x));
                size_t i = 0; while (i < b.size() && std::abs (b[i]) < 0.25f * peak) ++i;
                const float ms = (float) i * 1000.f / (float) fs;
                double e = 0; const size_t first = (size_t) (fs * 0.005);                   // the first 5 ms
                for (size_t k = 0; k < first; ++k) e += (double) b[k] * b[k];
                const float level = 10.f * (float) std::log10 (e / (double) first + 1e-20);
                loMs = std::min (loMs, ms);    hiMs = std::max (hiMs, ms);
                loDb = std::min (loDb, level); hiDb = std::max (hiDb, level);
                v.noteOff();
                for (int k = 0; k < 100 + note * 7; ++k) v.render (b.data(), chunk);        // uneven gaps
            }
            return Spread { hiMs - loMs, hiDb - loDb };
        };
        const auto tight = attackSpread (true), loose = attackSpread (false);
        const bool attackOk = tight.ms < 0.5f && tight.db < 1.0f        /* 1 dB: about the smallest audible step */;
        std::printf ("%s attack timing spread %.2f ms, level of first 5 ms within %.2f dB (free-running oscillators: %.2f ms, %.2f dB)\n",
                     attackOk ? "ok  " : "FAIL", tight.ms, tight.db, loose.ms, loose.db);
        ok &= attackOk;
        // (d) Sustain works on a held note in every envelope mode and shape
        for (int m = 0; m < 4; ++m)
        {
            auto held = [&] (float sustain)
            {
                VoiceParams p; p.envMode = m & 1; p.gateMode = (m & 2) != 0; p.ampSustain = sustain; p.accDecayMs = 30.f; p.mainDecayMs = 60.f;
                Voice v; v.prepare (fs); v.setParams (p);
                std::vector<float> b ((size_t) (fs * 0.05));
                v.noteOn (36, false, false);
                double s = 0;
                for (int i = 0; i < 9; ++i) { v.render (b.data(), (int) b.size()); s = 0; for (float x : b) s += (double) x * x; }
                return 10.0 * std::log10 (s / (double) b.size() + 1e-20);
            };
            const double full = held (1.f), half = held (0.5f), none = held (0.f);
            const bool fine = full - none > 40.0 && full - half > 4.0 && full - half < 8.0;
            std::printf ("%s sustain mode %d shape %d after 450 ms: 100%% %.1f dB, 50%% %.1f dB, 0%% %.1f dB\n",
                         fine ? "ok  " : "FAIL", m & 1, m >> 1, full, half, none);
            ok &= fine;
        }

        // (e) every distortion type, soft to full drive: finite, controlled level, silent when silent
        for (int type = 0; type < Pedal::kNumTypes; ++type)
            for (float drive : { 0.f, 0.5f, 1.f })
            {
                Pedal d; d.prepare ((float) fs);
                PedalParams pp; pp.on = true; pp.type = type; pp.drive = drive; d.setParams (pp);
                float peak = 0.f, rest = 0.f; bool finite = true;
                for (int i = 0; i < 96000; ++i)
                {
                    const float x = i < 48000 ? 0.5f * std::sin (6.2831853f * 110.f * (float) i / (float) fs) : 0.f;
                    const float y = d.process (x);
                    finite &= std::isfinite (y);
                    if (i > 4000 && i < 48000) peak = std::max (peak, std::abs (y));
                    if (i > 90000) rest = std::max (rest, std::abs (y));
                }
                const bool fine = finite && peak > 0.05f && peak < 1.6f && rest < 0.01f;
                std::printf ("%s distortion %d drive %.1f: peak %.2f\n", fine ? "ok  " : "FAIL", type, drive, peak);
                ok &= fine;
            }

        // (f) chorus / phaser: finite and bounded when on, bit-exact pass-through when off
        std::vector<float> in (4096), L (4096), R (4096);
        for (int style = -1; style < Chorus::kNumStyles; ++style)
        {
            Chorus ch; Phaser ph;
            ChorusParams cp; cp.on = style >= 0; cp.style = std::max (0, style); cp.depth = 1.f; cp.mix = 1.f; cp.rateHz = 6.f;
            PhaserParams pp; pp.on = style >= 0; pp.depth = 1.f; pp.feedback = 1.f; pp.mix = 1.f; pp.rateHz = 8.f;
            ch.setParams (cp); ph.setParams (pp);
            ch.prepare (48000.f); ph.prepare (48000.f);
            float peak = 0.f; bool finite = true, exact = true;
            for (int block = 0; block < 40; ++block)
            {
                for (size_t i = 0; i < in.size(); ++i) in[i] = 0.5f * std::sin (6.2831853f * 0.0023f * (float) i * (1.f + (float) block));
                L = in; R = in;
                ph.process (L.data(), R.data(), (int) L.size());
                ch.process (L.data(), R.data(), (int) L.size());
                for (size_t i = 0; i < in.size(); ++i)
                {
                    finite &= std::isfinite (L[i]) && std::isfinite (R[i]);
                    peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
                    exact &= L[i] == in[i] && R[i] == in[i];
                }
            }
            const bool fine = finite && peak < 2.f && (style >= 0 || exact);
            std::printf ("%s chorus + phaser %s: peak %.2f\n", fine ? "ok  " : "FAIL", style < 0 ? "off (bit-exact)" : "on", peak);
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
