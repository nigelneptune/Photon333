// CPU benchmark. Uses only calls that exist since v0.1.2, so the same file can be compiled
// against an older tag for a like-for-like comparison (see .github/workflows/bench.yml).
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Parameters.h"
#include <cstdio>

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    constexpr double sr = 48000.0, seconds = 20.0;
    constexpr int block = 256;

    struct Case { const char* name; bool play; float quality; bool oscB; bool stereo = false; };
    for (const Case& c : { Case { "stopped, HQ", false, 1.f, false }, Case { "playing, HQ", true, 1.f, false },
                           Case { "playing, Eco", true, 0.f, false }, Case { "playing, HQ, both oscillators + FM", true, 1.f, true },
                           Case { "playing, HQ, spread + chorus + phaser", true, 1.f, false, true } })
    {
        PhotonProcessor p;
        auto set = [&p] (const char* id, float v) { if (auto* rp = p.apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (v)); };
        for (auto* rp : p.getParameters()) rp->setValueNotifyingHost (rp->getDefaultValue());
        for (int i = 0; i < 64; ++i)
        {
            Photon::Step s; s.note = (i * 5) % 12; s.accent = i % 4 == 0; s.slide = i % 5 == 0;
            p.bank.set (0, i, s);
        }
        set (pid::seqSync, 0.f); set (pid::seqRun, c.play ? 1.f : 0.f); set (pid::osMode, c.quality);
        if (c.oscB) { set (pid::oscBLevel, 0.7f); set (pid::pmAmtBA, 0.4f); set (pid::fmAmtB, 0.4f); }

        if (c.stereo) { set ("stereo_spread", 100.f); set ("fx_chOn", 1.f); set ("fx_phOn", 1.f); }   // older versions skip unknown IDs

        p.setPlayConfigDetails (0, 2, sr, block);
        p.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        double best = 1e9;
        for (int pass = 0; pass < 3; ++pass)
        {
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            for (int b = 0; b < (int) (sr * seconds / block); ++b) p.processBlock (buf, midi);
            best = std::min (best, juce::Time::getMillisecondCounterHiRes() - t0);
        }
        std::printf ("cpu %-36s %6.2f %% of one core\n", c.name, best / (seconds * 10.0));
    }
    return 0;
}