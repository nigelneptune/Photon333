#include "Presets.h"
#include "Parameters.h"

namespace Photon
{
// One sustained C2 per bar: the note is tied across all 16 steps (no retrigger).
static constexpr const char* kPillar = "C2 ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~";

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> presets
    {
        // ---- 1-note showcases: dry, open, long. Width 0 %, Boost 0 dB, no drive. ----
        { "01 Dry Saw Pillar",
          { { pid::oscAShape, 0.0f }, { pid::oscALevel, 0.85f }, { pid::oscASub, 0.0f },
            { pid::oscBShape, 0.0f }, { pid::oscBLevel, 0.40f }, { pid::oscBFine, 7.0f },
            { pid::oscDrift, 0.25f },
            { pid::fltSlope, 0 }, { pid::fltGain, 0.0f }, { pid::fltCutoff, 6500.f }, { pid::fltRes, 0.12f },
            { pid::fltResMax, 0.85f }, { pid::fltAccent, 0.2f }, { pid::hpfCutoff, 10.f },
            { pid::fenvAmt, 0.5f }, { pid::fenvDecay, 1800.f },
            { pid::accDecay, 800.f }, { pid::mainDecay, 3000.f }, { pid::ampRelease, 1400.f },
            { pid::overdrive, 0.0f }, { pid::bassBoost, 1 }, { pid::glideTime, 60.f }, { pid::volume, -8.f },
            { pid::outBoost, 0 }, { pid::outWidth, 0.f }, { pid::outLimiter, 1 },
            { pid::seqTempo, 120.f }, { pid::seqLength, 16 } },
          kPillar },

        { "02 Dry Square Pillar",
          { { pid::oscAShape, 1.0f }, { pid::oscALevel, 0.80f }, { pid::oscASub, 0.45f },
            { pid::oscBLevel, 0.0f }, { pid::oscDrift, 0.20f },
            { pid::fltSlope, 0 }, { pid::fltGain, 0.0f }, { pid::fltCutoff, 1600.f }, { pid::fltRes, 0.08f },
            { pid::fltResMax, 0.85f }, { pid::fltAccent, 0.2f }, { pid::hpfCutoff, 10.f },
            { pid::fenvAmt, 1.2f }, { pid::fenvDecay, 2500.f },
            { pid::accDecay, 900.f }, { pid::mainDecay, 3000.f }, { pid::ampRelease, 1100.f },
            { pid::overdrive, 0.0f }, { pid::bassBoost, 1 }, { pid::glideTime, 60.f }, { pid::volume, -8.f },
            { pid::outBoost, 0 }, { pid::outWidth, 0.f }, { pid::outLimiter, 1 },
            { pid::seqTempo, 120.f }, { pid::seqLength, 16 } },
          kPillar },

        // ---- grooves -------------------------------------------------------------------
        { "03 Classic 303 Rain",
          { { pid::fltSlope, 0 }, { pid::fltCutoff, 420.f }, { pid::fltRes, 0.80f }, { pid::fltResMax, 0.90f },
            { pid::fenvAmt, 3.0f }, { pid::fenvDecay, 300.f }, { pid::fltAccent, 0.75f }, { pid::ampAccent, 0.6f },
            { pid::accDecay, 150.f }, { pid::mainDecay, 240.f }, { pid::glideTime, 70.f }, { pid::seqTempo, 126.f } },
          "A1 A1a A2s E2 A1 G1a A1s A2 C2a A1 D#2s E2 A1 ~ G2as A1" },

        { "04 Squelch Walk",
          { { pid::fltCutoff, 360.f }, { pid::fltRes, 0.85f }, { pid::fltResMax, 0.92f }, { pid::fenvAmt, 3.4f },
            { pid::fenvDecay, 220.f }, { pid::fltAccent, 0.8f }, { pid::seqSwing, 56.f }, { pid::overdrive, 0.2f },
            { pid::accDecay, 120.f }, { pid::mainDecay, 200.f }, { pid::seqTempo, 128.f } },
          "C2 C2a C3 C2 D#2s F2 C2a C2 G2s G#2 C2 C3a C2 A#1s C2 C2a" },

        { "05 7-Pole Sub Anchor",
          { { pid::fltSlope, 1 }, { pid::fltCutoff, 220.f }, { pid::fltRes, 0.40f }, { pid::oscASub, 0.65f },
            { pid::oscAShape, 0.3f }, { pid::fenvAmt, 1.6f }, { pid::fenvDecay, 400.f }, { pid::mainDecay, 600.f },
            { pid::accDecay, 200.f }, { pid::bassBoost, 1 }, { pid::ampRelease, 80.f }, { pid::seqTempo, 124.f } },
          "E1a ~ - E1 - - E1s G1 E1a ~ - D1 - E1 ~ -" },

        { "06 Acid Stab & Decay",
          { { pid::fltCutoff, 650.f }, { pid::fltRes, 0.78f }, { pid::fenvAmt, 2.8f }, { pid::fenvDecay, 140.f },
            { pid::accDecay, 900.f }, { pid::mainDecay, 60.f }, { pid::ampAccent, 0.7f }, { pid::ampRelease, 300.f },
            { pid::fltAccent, 0.7f }, { pid::seqTempo, 127.f } },
          "D2a ~ ~ - D2 D2 - D3 D2a ~ - D2 F2 - D2 C2" },

        { "07 FM Laser Bass",
          { { pid::oscBLevel, 0.5f }, { pid::oscBPitch, 7.f }, { pid::pmAmtBA, 0.5f }, { pid::pmShapeBA, 0.0f },
            { pid::pmEnvAmt, 36.f }, { pid::pmDecay, 45.f }, { pid::fltCutoff, 1400.f }, { pid::fltRes, 0.5f },
            { pid::fenvAmt, 2.0f }, { pid::fenvDecay, 150.f }, { pid::mainDecay, 120.f }, { pid::accDecay, 60.f },
            { pid::overdrive, 0.15f }, { pid::seqTempo, 130.f } },
          "C2a - C2 C3 - C2a A#1 - C2a - D#2 C2 - G1a C2 C2r2" },

        { "08 Hard Sync Screamer",
          { { pid::hardSync, 1 }, { pid::oscALevel, 0.3f }, { pid::oscBLevel, 0.8f }, { pid::oscBPitch, 12.f },
            { pid::pmEnvAmt, 24.f }, { pid::pmDecay, 300.f }, { pid::fltCutoff, 1800.f }, { pid::fltRes, 0.55f },
            { pid::fltGain, 4.f }, { pid::overdrive, 0.4f }, { pid::volume, -12.f }, { pid::mainDecay, 400.f },
            { pid::glideTime, 90.f }, { pid::seqTempo, 132.f } },
          "A2a C3s D3 E3 - A2 G3as E3 D3 C3a ~ A2 - E3s G3 A3a" },

        { "09 Liquid Slide Lead",
          { { pid::glideTime, 180.f }, { pid::fltCutoff, 900.f }, { pid::fltRes, 0.70f }, { pid::fenvAmt, 1.8f },
            { pid::fenvDecay, 500.f }, { pid::mainDecay, 900.f }, { pid::oscAShape, 0.15f }, { pid::oscBLevel, 0.3f },
            { pid::oscBFine, 8.f }, { pid::oscDrift, 0.15f }, { pid::outWidth, 20.f }, { pid::ampRelease, 250.f },
            { pid::seqTempo, 122.f } },
          "E2s G2s A2 ~ C3s B2s A2 - E2s G2s A2 ~ D3as C3s B2 G2" },

        { "10 Percussive Zap",
          { { pid::pmEnvAmt, 48.f }, { pid::pmDecay, 18.f }, { pid::oscBLevel, 0.7f }, { pid::pmAmtBA, 0.2f },
            { pid::fltCutoff, 2500.f }, { pid::fltRes, 0.4f }, { pid::fenvAmt, 2.0f }, { pid::fenvDecay, 60.f },
            { pid::mainDecay, 40.f }, { pid::accDecay, 30.f }, { pid::ampAccent, 0.8f }, { pid::seqTempo, 128.f } },
          "C2a - C2 - C2a C2 - C2 C2a - C2r3 - C2a - C3 C2" },
    };
    return presets;
}

static void resetAllToDefaults (juce::AudioProcessorValueTreeState& apvts)
{
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->getParameterID() != pid::seqRun && rp->getParameterID() != pid::seqSync
                && rp->getParameterID() != pid::osMode)               // CPU choice is the user's, not the patch's
                rp->setValueNotifyingHost (rp->getDefaultValue());
}

void applyPreset (const FactoryPreset& preset, juce::AudioProcessorValueTreeState& apvts, PatternBank& bank)
{
    resetAllToDefaults (apvts);

    for (auto& [id, value] : preset.params)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));

    PatternSteps steps;
    const int n = parsePatternText (preset.pattern, steps);
    bank.setPattern (0, steps);

    const bool explicitLength = std::any_of (preset.params.begin(), preset.params.end(),
                                             [] (auto& kv) { return juce::String (kv.first) == pid::seqLength; });
    if (auto* len = apvts.getParameter (pid::seqLength))
        if (! explicitLength)
            len->setValueNotifyingHost (len->convertTo0to1 ((float) juce::jlimit (1, kMaxSteps, n)));
    if (auto* pat = apvts.getParameter (pid::seqPattern))
        pat->setValueNotifyingHost (pat->convertTo0to1 (1.f));
}

void applyInitPatch (juce::AudioProcessorValueTreeState& apvts)
{
    resetAllToDefaults (apvts);
}
}
