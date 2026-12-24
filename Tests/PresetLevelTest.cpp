// Headroom check for every factory preset: renders each program through the real
// processor (sequencer running, internal clock, limiter OFF so the raw level is seen)
// and requires the peak to sit at or below -6 dBFS at 0 dB Output Boost - the same
// headroom a hardware instrument leaves. +6 / +12 dB boost stays a user choice.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Parameters.h"
#include <cstdio>
#include <cmath>

bool runStateTests();                                             // StateTest.cpp
bool runStereoTests();                                            // StereoTest.cpp

static void setParam (PhotonProcessor& p, const char* id, float plain)
{
    if (auto* rp = p.apvts.getParameter (id))
        rp->setValueNotifyingHost (rp->convertTo0to1 (plain));
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    bool ok = true;
    constexpr double sr = 48000.0;
    constexpr int block = 512;
    constexpr float maxPeakDb = -6.0f, minPeakDb = -40.0f;

    PhotonProcessor probe;
    const int n = probe.numPresets();
    std::printf ("Preset headroom (48 kHz, 0 dB boost, limiter off, 8 s each). Limit %.1f dBFS\n", maxPeakDb);

    for (int i = 0; i < n; ++i)
    {
        PhotonProcessor proc;
        proc.loadPreset (i);
        setParam (proc, pid::seqSync, 0.f);
        setParam (proc, pid::seqRun, 1.f);
        setParam (proc, pid::outBoost, 0.f);
        setParam (proc, pid::outLimiter, 0.f);
        proc.setPlayConfigDetails (0, 2, sr, block);
        proc.prepareToPlay (sr, block);

        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        float peak = 0.f; double sumSq = 0.0; long count = 0;
        const int blocks = (int) (sr * 8.0 / block);
        for (int b = 0; b < blocks; ++b)
        {
            buf.clear(); midi.clear();
            proc.processBlock (buf, midi);
            if (b < (int) (sr * 0.25 / block)) continue;              // let smoothers settle
            for (int c = 0; c < buf.getNumChannels(); ++c)
                for (int s = 0; s < block; ++s)
                {
                    const float x = buf.getSample (c, s);
                    if (! std::isfinite (x)) { peak = 1e9f; break; }
                    peak = std::max (peak, std::abs (x));
                    sumSq += (double) x * x; ++count;
                }
        }
        proc.releaseResources();

        const float pkDb = 20.f * std::log10 (std::max (peak, 1e-9f));
        const float rmsDb = 10.f * (float) std::log10 (sumSq / (double) std::max (1L, count) + 1e-20);
        const bool fine = pkDb <= maxPeakDb && pkDb >= minPeakDb;
        std::printf ("%s %-32s peak %6.1f dBFS  rms %6.1f dBFS  (suggest volume %+5.1f dB)\n",
                     fine ? "ok  " : "FAIL", proc.presetName (i).toRawUTF8(), pkDb, rmsDb,
                     proc.apvts.getRawParameterValue (pid::volume)->load() + (-7.0f - pkDb));
        ok &= fine;
    }
    ok &= runStateTests();
    ok &= runStereoTests();
    std::printf (ok ? "\nALL PRESETS HAVE HEADROOM, PROJECT RECALL OK\n" : "\nPROCESSOR CHECK FAILED\n");
    return ok ? 0 : 1;
}
