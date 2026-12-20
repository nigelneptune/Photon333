#include "Presets.h"
#include "Parameters.h"

namespace Photon
{
const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets
    {
        { "01 Classic Squelch 3P",
          { { pid::fltSlope, 0 }, { pid::fltCutoff, 380 }, { pid::fltRes, 0.82f }, { pid::fltResMax, 0.9f },
            { pid::fenvAmt, 3.2f }, { pid::fenvDecay, 320 }, { pid::fltAccent, 0.75f }, { pid::ampAccent, 0.6f },
            { pid::accDecay, 140 }, { pid::mainDecay, 220 }, { pid::glideTime, 60 }, { pid::seqTempo, 128 } },
          "A1 A1a A2s E2 A1 G1a A1s A2 C2a A1 D#2s E2 A1 A1a G2s A1" },

        { "02 Bubble Square Acid",
          { { pid::oscAShape, 1.0f }, { pid::fltCutoff, 520 }, { pid::fltRes, 0.7f }, { pid::fenvAmt, 2.6f },
            { pid::fenvDecay, 180 }, { pid::fltAccent, 0.6f }, { pid::seqSwing, 57 }, { pid::bassBoost, 1 },
            { pid::seqTempo, 124 } },
          "C2 C2 C3a C2s D#2 C2 G1a C2 C2s C3 A#1 C2a F2s G2 C2 C2a" },

        { "03 Seven-Pole Screamer",
          { { pid::fltSlope, 1 }, { pid::fltCutoff, 900 }, { pid::fltRes, 0.97f }, { pid::fltResMax, 1.0f },
            { pid::fltGain, 6 }, { pid::fenvAmt, 2.0f }, { pid::fenvDecay, 600 }, { pid::overdrive, 0.45f },
            { pid::oscAShape, 0.2f }, { pid::mainDecay, 900 }, { pid::glideTime, 120 }, { pid::volume, -10 },
            { pid::seqTempo, 138 } },
          "E3as G3s A3 - E3a D3s E3 B2 E3as G3 A3s C4a B3s A3 G3 E3" },

        { "04 FM Laser Bass",
          { { pid::oscBLevel, 0.6f }, { pid::oscBPitch, 7 }, { pid::hardSync, 1 }, { pid::pmAmtBA, 0.45f },
            { pid::pmShapeBA, 0.0f }, { pid::pmEnvAmt, 36 }, { pid::pmDecay, 45 }, { pid::fltCutoff, 1400 },
            { pid::fltRes, 0.5f }, { pid::fenvAmt, 2.0f }, { pid::fenvDecay, 150 }, { pid::mainDecay, 120 },
            { pid::accDecay, 60 }, { pid::seqTempo, 130 } },
          "C2a - C2 C3 - C2a A#1 - C2a - D#2 C2 - G1a C2 r2 C2" },

        { "05 Swung Ratchet Groove",
          { { pid::fltCutoff, 450 }, { pid::fltRes, 0.75f }, { pid::fenvAmt, 2.8f }, { pid::fenvDecay, 260 },
            { pid::seqSwing, 66 }, { pid::fltAccent, 0.7f }, { pid::hpfCutoff, 40 }, { pid::seqTempo, 122 } },
          "F1a F1 F2s F1 r2 G#1 F1a p70 C2s F1 F1 r3 D#2a F1 F2 p60 F1s G1 F1a r2 C2 p80" },

        { "06 Phase Crunch",
          { { pid::odType, 1 }, { pid::overdrive, 0.65f }, { pid::bassBoost, 1 }, { pid::oscAShape, 0.5f },
            { pid::oscASub, 0.4f }, { pid::fltCutoff, 600 }, { pid::fltRes, 0.8f }, { pid::fenvAmt, 2.4f },
            { pid::volume, -12 }, { pid::seqTempo, 132 } },
          "D2a D2 D3s D2 F2a D2 D2s C3 D2a A#1 D2 D3as C3s A2 F2a D2" },

        { "07 Warp Cross-Mod",
          { { pid::fmType, 2 }, { pid::fmCvAmt, 0.7f }, { pid::oscBLevel, 0.35f }, { pid::oscBPitch, -5 },
            { pid::fmAmtB, 0.35f }, { pid::fmShapeB, 1.0f }, { pid::pmAmtAB, 0.25f }, { pid::fltCutoff, 700 },
            { pid::fltRes, 0.72f }, { pid::lfoAmt, 0.35f }, { pid::lfoRate, 2 }, { pid::seqTempo, 126 } },
          "G1 G2a G1 A#1s C2 G1 G2as F2 G1 D2a G1s A#1 G1 G2a F2s D2" },

        { "08 Sub Rumble Techno",
          { { pid::fltSlope, 1 }, { pid::oscASub, 0.7f }, { pid::oscBSub, 0.3f }, { pid::oscBLevel, 0.4f },
            { pid::oscBFine, 9 }, { pid::fltCutoff, 260 }, { pid::fltRes, 0.45f }, { pid::fenvAmt, 1.8f },
            { pid::ampShape, 1 }, { pid::seqLength, 32 }, { pid::seqTempo, 134 } },
          "A0a - A0 - A0a - A0s A1 A0a - A0 - C1a - A0 G0 "
          "A0a - A0 - A0a - A0s A1 A0a - E1 - G1as F1 E1 C1" },
    };
    return presets;
}

int parsePattern (const juce::String& text, PatternBank& bank, int pat)
{
    bank.clearPattern (pat);
    auto tokens = juce::StringArray::fromTokens (text, " ", "");
    tokens.removeEmptyStrings();

    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int i = 0;
    for (auto tok : tokens)
    {
        if (i >= kMaxSteps) break;
        Step st;
        if (tok == "-") { st.gate = false; bank.set (pat, i++, st); continue; }

        int noteLen = (tok.length() > 1 && tok[1] == '#') ? 2 : 1;
        auto name = tok.substring (0, noteLen).toUpperCase();
        for (int n = 0; n < 12; ++n) if (name == names[n]) st.note = n;
        st.octave = juce::jlimit (-2, 2, tok.substring (noteLen, noteLen + 1).getIntValue() - 2);

        auto flags = tok.substring (noteLen + 1);
        for (int c = 0; c < flags.length(); ++c)
        {
            const auto ch = flags[c];
            if (ch == 'a') st.accent = true;
            else if (ch == 's') st.slide = true;
            else if (ch == 'r') st.ratchet = juce::jlimit (1, 4, flags.substring (c + 1, c + 2).getIntValue());
            else if (ch == 'p') { st.prob = juce::jlimit (0, 100, flags.substring (c + 1).getIntValue()); break; }
        }
        bank.set (pat, i++, st);
    }
    return i;
}

void applyPreset (const FactoryPreset& preset, juce::AudioProcessorValueTreeState& apvts, PatternBank& bank)
{
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->getParameterID() != pid::seqRun && rp->getParameterID() != pid::seqSync)
                rp->setValueNotifyingHost (rp->getDefaultValue());

    for (auto& [id, value] : preset.params)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));

    // The DSL tokens "r2" / "p70" are written as separate words in a few presets
    // for readability; fold them onto the previous note before parsing.
    juce::String text (preset.pattern);
    auto words = juce::StringArray::fromTokens (text, " ", "");
    words.removeEmptyStrings();
    juce::StringArray merged;
    for (auto& w : words)
    {
        if ((w.startsWith ("r") || w.startsWith ("p")) && merged.size() > 0 && merged[merged.size() - 1] != "-")
            merged.set (merged.size() - 1, merged[merged.size() - 1] + w);
        else
            merged.add (w);
    }

    const int steps = parsePattern (merged.joinIntoString (" "), bank, 0);
    if (auto* len = apvts.getParameter (pid::seqLength))
        if (! std::any_of (preset.params.begin(), preset.params.end(), [] (auto& kv) { return juce::String (kv.first) == pid::seqLength; }))
            len->setValueNotifyingHost (len->convertTo0to1 ((float) juce::jlimit (1, kMaxSteps, steps)));
    if (auto* pat = apvts.getParameter (pid::seqPattern))
        pat->setValueNotifyingHost (pat->convertTo0to1 (1.f));
}
} // namespace Photon
