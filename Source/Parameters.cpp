#include "Parameters.h"

namespace Photon
{
using APF  = juce::AudioParameterFloat;
using APC  = juce::AudioParameterChoice;
using APB  = juce::AudioParameterBool;
using API  = juce::AudioParameterInt;
using NR   = juce::NormalisableRange<float>;
using Attr = juce::AudioParameterFloatAttributes;

static juce::ParameterID id (const char* s) { return { s, 1 }; }

static NR skewed (float lo, float hi, float centre)
{
    NR r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

static Attr unit (const char* label) { return Attr().withLabel (label); }

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p] (auto* param) { p.emplace_back (param); };

    const juce::StringArray ctrl { "Keyed", "Fixed" };

    // ---- Oscillator A -----------------------------------------------------
    // Hardware pitch knob spans ~1.66 octaves (manual); we give +/-12 st + fine.
    add (new APC (id (pid::oscACtrl),  "Osc A Control", ctrl, 0));
    add (new APF (id (pid::oscAPitch), "Osc A Pitch", NR (-12.f, 12.f, 0.01f), 0.f, unit ("st")));
    add (new APF (id (pid::oscAFine),  "Osc A Fine",  NR (-50.f, 50.f, 0.1f),  0.f, unit ("ct")));
    add (new APF (id (pid::oscAShape), "Osc A Shape", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::oscALevel), "Osc A Level", NR (0.f, 1.f), 0.85f));
    add (new APF (id (pid::oscASub),   "Sub A Level", NR (0.f, 1.f), 0.f));

    // ---- Envelopes / Amplifier --------------------------------------------
    add (new APF (id (pid::accDecay),  "Accent Decay", skewed (8.f, 1500.f, 150.f), 120.f, unit ("ms")));
    add (new APF (id (pid::mainDecay), "Main Decay",   skewed (8.f, 3000.f, 300.f), 260.f, unit ("ms")));
    add (new APC (id (pid::ampShape),  "Amp Shape",  juce::StringArray { "Envelope", "Gate" }, 0));
    add (new APC (id (pid::bassBoost), "Bass",       juce::StringArray { "Normal", "Boost" }, 0));
    add (new APC (id (pid::odType),    "Gain Type",  juce::StringArray { "Normal", "Phase" }, 0));
    add (new APF (id (pid::overdrive), "Overdrive",  NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::ampAccent), "Amp Accent", NR (0.f, 1.f), 0.5f));
    add (new APF (id (pid::volume),    "Volume",     NR (-48.f, 6.f, 0.1f), -6.f, unit ("dB")));

    // ---- Oscillator B -----------------------------------------------------
    add (new APC (id (pid::oscBCtrl),  "Osc B Control", ctrl, 0));
    add (new APF (id (pid::oscBPitch), "Osc B Pitch", NR (-12.f, 12.f, 0.01f), 0.f, unit ("st")));
    add (new APF (id (pid::oscBFine),  "Osc B Fine",  NR (-50.f, 50.f, 0.1f),  0.f, unit ("ct")));
    add (new APF (id (pid::oscBShape), "Osc B Shape", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::oscBLevel), "Osc B Level", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::oscBSub),   "Sub B Level", NR (0.f, 1.f), 0.f));
    add (new APB (id (pid::hardSync),  "Hard Sync A>B", false));
    add (new APF (id (pid::noiseLevel),"Noise Level", NR (0.f, 1.f), 0.f));

    // ---- Filter -----------------------------------------------------------
    add (new APF (id (pid::fltGain),   "Filter Gain", NR (0.f, 24.f, 0.1f), 0.f, unit ("dB")));
    add (new APC (id (pid::fltSlope),  "Slope", juce::StringArray { "3-Pole 18dB", "7-Pole 42dB" }, 0));
    add (new APF (id (pid::fltCutoff), "Cutoff",    skewed (30.f, 16000.f, 700.f), 500.f, unit ("Hz")));
    add (new APF (id (pid::fltRes),    "Resonance", NR (0.f, 1.f), 0.6f));
    add (new APF (id (pid::fltResMax), "Res Max",   NR (0.f, 1.f), 0.85f));
    add (new APF (id (pid::fltAccent), "Filter Accent", NR (0.f, 1.f), 0.5f));
    add (new APF (id (pid::hpfCutoff), "HPF Cutoff", skewed (10.f, 2000.f, 120.f), 10.f, unit ("Hz")));

    // ---- Glide ------------------------------------------------------------
    add (new APF (id (pid::glideTime), "Glide Time", skewed (2.f, 800.f, 60.f), 60.f, unit ("ms")));

    // ---- Pitch modulation -------------------------------------------------
    add (new APF (id (pid::pmShapeBA), "FM B>A Shape", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::pmAmtBA),   "FM B>A Amount", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::pmShapeAB), "FM A>B Shape", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::pmAmtAB),   "FM A>B Amount", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::pmDecay),   "Pitch Env Decay", skewed (2.f, 2000.f, 80.f), 60.f, unit ("ms")));
    add (new APF (id (pid::pmEnvAmt),  "Pitch Env Amount", NR (0.f, 48.f, 0.1f), 0.f, unit ("st")));

    // ---- Filter modulation ------------------------------------------------
    add (new APC (id (pid::fmType),    "Filter CV Type", juce::StringArray { "Off", "Normal", "Warp" }, 1));
    add (new APF (id (pid::fmCvAmt),   "Filter CV Amount", NR (0.f, 1.f), 0.35f));
    add (new APF (id (pid::fmShapeB),  "Filter Osc B Shape", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::fmAmtB),    "Filter Osc B Amount", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::fenvDecay), "Filter Env Decay", skewed (30.f, 3000.f, 300.f), 300.f, unit ("ms")));
    add (new APF (id (pid::fenvAmt),   "Filter Env Amount", NR (0.f, 6.f, 0.01f), 2.5f, unit ("oct")));

    // ---- LFO --------------------------------------------------------------
    add (new APC (id (pid::lfoRate),   "LFO Rate", juce::StringArray { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T", "1/32" }, 4));
    add (new APC (id (pid::lfoShape),  "LFO Shape", juce::StringArray { "Triangle", "Saw", "Square", "S&H" }, 0));
    add (new APC (id (pid::lfoDest),   "LFO Dest",  juce::StringArray { "Cutoff", "Pitch", "Shape" }, 0));
    add (new APF (id (pid::lfoAmt),    "LFO Amount", NR (0.f, 1.f), 0.f));

    // ---- Sequencer --------------------------------------------------------
    add (new APB (id (pid::seqRun),    "Run", false));
    add (new APB (id (pid::seqSync),   "Host Sync", true));
    add (new APF (id (pid::seqTempo),  "Tempo", NR (20.f, 300.f, 0.1f), 125.f, unit ("BPM")));
    add (new APC (id (pid::seqRate),   "Step Rate", juce::StringArray { "1/8", "1/16", "1/16T", "1/32" }, 1));
    add (new API (id (pid::seqLength), "Length", 1, kMaxSteps, 16));
    add (new APF (id (pid::seqSwing),  "Swing", NR (50.f, 75.f, 0.1f), 50.f, unit ("%")));
    add (new API (id (pid::seqPattern),"Pattern", 1, kNumPatterns, 1));
    add (new API (id (pid::seqTrans),  "Transpose", -24, 24, 0));
    add (new APB (id (pid::seqKeyTrans),"Key Transpose", true));
    add (new APB (id (pid::remixOn),   "Remix Active", false));
    add (new APF (id (pid::remixX),    "Remix X", NR (0.f, 1.f), 0.f));
    add (new APF (id (pid::remixY),    "Remix Y", NR (0.f, 1.f), 0.f));

    return { p.begin(), p.end() };
}

juce::String formatParamForDisplay (const juce::RangedAudioParameter& p)
{
    auto text = p.getCurrentValueAsText();
    auto label = p.getLabel();
    if (label.isNotEmpty() && ! text.endsWith (label))
        text << " " << label;
    return text;
}
} // namespace Photon
