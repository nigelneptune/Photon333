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
        // ---- Nigel Neptune's own patches: values as saved in the .vstpreset files, --
        // ---- only Volume is lower, to leave the same headroom as every other preset ------------
        { "01 Neptune Saw Blip",
          { { pid::envMode, 0 }, { pid::ampShape, 1 }, { pid::oscAShape, 0.0f }, { pid::oscALevel, 0.85f },
            { pid::oscDrift, 0.20143f }, { pid::fltSlope, 1 }, { pid::fltCutoff, 608.165f }, { pid::fltRes, 0.0f },
            { pid::fltResMax, 1.0f }, { pid::fltAccent, 0.0f }, { pid::fmType, 0 }, { pid::fmCvAmt, 0.0f },
            { pid::fenvAmt, 4.41f }, { pid::fenvDecay, 99.0585f }, { pid::accFltDecay, 235.863f }, { pid::modEnvPlus, 1 },
            { pid::accDecay, 30.494f }, { pid::mainDecay, 59.691f }, { pid::ampRelease, 171.336f }, { pid::ampAccent, 0.8043f },
            { pid::bassBoost, 1 }, { pid::glideTime, 65.f }, { pid::pmDecay, 21.245f }, { pid::volume, -13.f },
            { pid::seqTempo, 124.f } },
          "A1 - A1a A2 - A1 G1s A1 - A1a C2 - A1 A1 E2s A1" },

        { "02 Neptune Saw Blip 2",
          { { pid::envMode, 1 }, { pid::ampShape, 1 }, { pid::oscACtrl, 1 }, { pid::oscAShape, 0.0f }, { pid::oscALevel, 0.85f },
            { pid::oscASub, 0.61345f }, { pid::oscDrift, 0.20143f }, { pid::fltSlope, 1 }, { pid::fltCutoff, 656.66f },
            { pid::fltRes, 0.0f }, { pid::fltResMax, 1.0f }, { pid::fltAccent, 0.5858f }, { pid::fmType, 2 }, { pid::fmCvAmt, 0.0f },
            { pid::fenvAmt, 5.74f }, { pid::fenvDecay, 276.968f }, { pid::accFltDecay, 248.692f },
            { pid::accDecay, 30.494f }, { pid::mainDecay, 133.292f }, { pid::ampRelease, 295.377f }, { pid::ampAccent, 0.60962f },
            { pid::bassBoost, 1 }, { pid::glideTime, 2.0056f }, { pid::pmDecay, 48.642f }, { pid::volume, -16.f },
            { pid::remixX, 0.66922f }, { pid::remixY, 0.01716f }, { pid::seqKeyTrans, 0 }, { pid::seqTempo, 145.f } },
          "A1 - A1a A2 - A1 G1s A1 - A1a C2 - A1 A1 E2s A1" },

        // ---- 1-note showcases: dry, open, long. Width 0 %, Boost 0 dB, no drive. ----
        { "03 Dry Saw Pillar",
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

        { "04 Dry Square Pillar",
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
        { "05 Classic 303 Rain",
          { { pid::fltSlope, 0 }, { pid::fltCutoff, 420.f }, { pid::fltRes, 0.80f }, { pid::fltResMax, 0.90f },
            { pid::fenvAmt, 3.0f }, { pid::fenvDecay, 300.f }, { pid::fltAccent, 0.75f }, { pid::ampAccent, 0.6f },
            { pid::accDecay, 150.f }, { pid::mainDecay, 240.f }, { pid::glideTime, 70.f }, { pid::seqTempo, 126.f } },
          "A1 A1a A2s E2 A1 G1a A1s A2 C2a A1 D#2s E2 A1 ~ G2as A1" },

        { "06 Squelch Walk",
          { { pid::volume, -9.5f }, { pid::fltCutoff, 360.f }, { pid::fltRes, 0.85f }, { pid::fltResMax, 0.92f }, { pid::fenvAmt, 3.4f },
            { pid::fenvDecay, 220.f }, { pid::fltAccent, 0.8f }, { pid::seqSwing, 56.f }, { pid::overdrive, 0.2f },
            { pid::accDecay, 120.f }, { pid::mainDecay, 200.f }, { pid::seqTempo, 128.f } },
          "C2 C2a C3 C2 D#2s F2 C2a C2 G2s G#2 C2 C3a C2 A#1s C2 C2a" },

        { "07 7-Pole Sub Anchor",
          { { pid::volume, -14.f }, { pid::envMode, 1 }, { pid::fltSlope, 1 }, { pid::fltCutoff, 220.f }, { pid::fltRes, 0.40f }, { pid::oscASub, 0.65f },
            { pid::oscAShape, 0.3f }, { pid::fenvAmt, 1.6f }, { pid::fenvDecay, 400.f }, { pid::mainDecay, 600.f },
            { pid::accDecay, 200.f }, { pid::bassBoost, 1 }, { pid::ampRelease, 80.f }, { pid::seqTempo, 124.f } },
          "E1a ~ - E1 - - E1s G1 E1a ~ - D1 - E1 ~ -" },

        { "08 Acid Stab & Decay",
          { { pid::envMode, 1 }, { pid::fltCutoff, 650.f }, { pid::fltRes, 0.78f }, { pid::fenvAmt, 2.8f }, { pid::fenvDecay, 140.f },
            { pid::accDecay, 900.f }, { pid::mainDecay, 60.f }, { pid::ampAccent, 0.7f }, { pid::ampRelease, 300.f },
            { pid::fltAccent, 0.7f }, { pid::seqTempo, 127.f } },
          "D2a ~ ~ - D2 D2 - D3 D2a ~ - D2 F2 - D2 C2" },

        { "09 FM Laser Bass",
          { { pid::envMode, 1 }, { pid::oscBLevel, 0.5f }, { pid::oscBPitch, 7.f }, { pid::pmAmtBA, 0.5f }, { pid::pmShapeBA, 0.0f },
            { pid::pmEnvAmt, 36.f }, { pid::pmDecay, 45.f }, { pid::fltCutoff, 1400.f }, { pid::fltRes, 0.5f },
            { pid::fenvAmt, 2.0f }, { pid::fenvDecay, 150.f }, { pid::mainDecay, 120.f }, { pid::accDecay, 60.f },
            { pid::overdrive, 0.15f }, { pid::seqTempo, 130.f } },
          "C2a - C2 C3 - C2a A#1 - C2a - D#2 C2 - G1a C2 C2r2" },

        { "10 Hard Sync Screamer",
          { { pid::envMode, 1 }, { pid::hardSync, 1 }, { pid::oscALevel, 0.3f }, { pid::oscBLevel, 0.8f }, { pid::oscBPitch, 12.f },
            { pid::pmEnvAmt, 24.f }, { pid::pmDecay, 300.f }, { pid::fltCutoff, 1800.f }, { pid::fltRes, 0.55f },
            { pid::fltGain, 4.f }, { pid::overdrive, 0.4f }, { pid::volume, -17.f }, { pid::mainDecay, 400.f },
            { pid::glideTime, 90.f }, { pid::seqTempo, 132.f } },
          "A2a C3s D3 E3 - A2 G3as E3 D3 C3a ~ A2 - E3s G3 A3a" },

        { "11 Liquid Slide Lead",
          { { pid::envMode, 1 }, { pid::glideTime, 180.f }, { pid::fltCutoff, 900.f }, { pid::fltRes, 0.70f }, { pid::fenvAmt, 1.8f },
            { pid::fenvDecay, 500.f }, { pid::mainDecay, 900.f }, { pid::oscAShape, 0.15f }, { pid::oscBLevel, 0.3f },
            { pid::oscBFine, 8.f }, { pid::oscDrift, 0.15f }, { pid::outWidth, 20.f }, { pid::ampRelease, 250.f },
            { pid::seqTempo, 122.f } },
          "E2s G2s A2 ~ C3s B2s A2 - E2s G2s A2 ~ D3as C3s B2 G2" },

        { "12 Percussive Zap",
          { { pid::envMode, 1 }, { pid::pmEnvAmt, 48.f }, { pid::pmDecay, 18.f }, { pid::oscBLevel, 0.7f }, { pid::pmAmtBA, 0.2f },
            { pid::fltCutoff, 2500.f }, { pid::fltRes, 0.4f }, { pid::fenvAmt, 2.0f }, { pid::fenvDecay, 60.f },
            { pid::mainDecay, 40.f }, { pid::accDecay, 30.f }, { pid::ampAccent, 0.8f }, { pid::seqTempo, 128.f } },
          "C2a - C2 - C2a C2 - C2 C2a - C2r3 - C2a - C3 C2" },

        // ---- v0.1.2 "Creamy Blip" pack ------------------------------------------------------
        // Saw, ENV MOD near the top, a medium creamy decay and BASS BOOST on. 777 Blip VCA,
        // so every step is a rounded analog blip rather than a held drone. Headroom: every
        // preset peaks at or below -6 dBFS at 0 dB boost (checked by PresetLevelTest in CI).
        { "13 Creamy Blip",
          { { pid::envMode, 1 }, { pid::oscAShape, 0.0f }, { pid::oscALevel, 0.85f }, { pid::oscDrift, 0.18f },
            { pid::fltSlope, 0 }, { pid::fltCutoff, 300.f }, { pid::fltRes, 0.50f }, { pid::fltResMax, 0.85f },
            { pid::fenvAmt, 4.6f }, { pid::fenvDecay, 420.f }, { pid::fltAccent, 0.55f }, { pid::accFltDecay, 220.f },
            { pid::accDecay, 180.f }, { pid::mainDecay, 420.f }, { pid::ampRelease, 60.f }, { pid::ampAccent, 0.45f },
            { pid::bassBoost, 1 }, { pid::glideTime, 65.f }, { pid::volume, -3.f }, { pid::seqTempo, 124.f } },
          "A1 - A1a A2 - A1 G1s A1 - A1a C2 - A1 A1 E2s A1" },

        { "14 Creamy Blip Deep",
          { { pid::envMode, 1 }, { pid::oscAShape, 0.0f }, { pid::oscASub, 0.25f }, { pid::oscDrift, 0.2f },
            { pid::fltCutoff, 240.f }, { pid::fltRes, 0.42f }, { pid::fenvAmt, 4.9f }, { pid::fenvDecay, 380.f },
            { pid::fltAccent, 0.5f }, { pid::accDecay, 200.f }, { pid::mainDecay, 520.f }, { pid::ampRelease, 70.f },
            { pid::bassBoost, 1 }, { pid::volume, -6.f }, { pid::seqTempo, 122.f } },
          "E1 - E1 E1a - E1 G1s E1 - E1 E1a - D1 E1 - B0s" },

        { "15 Creamy Blip Rolling",
          { { pid::envMode, 1 }, { pid::oscAShape, 0.0f }, { pid::oscBLevel, 0.25f }, { pid::oscBFine, 6.f },
            { pid::fltCutoff, 330.f }, { pid::fltRes, 0.55f }, { pid::fenvAmt, 4.4f }, { pid::fenvDecay, 300.f },
            { pid::fltAccent, 0.6f }, { pid::accDecay, 150.f }, { pid::mainDecay, 330.f }, { pid::ampRelease, 50.f },
            { pid::bassBoost, 1 }, { pid::seqSwing, 55.f }, { pid::volume, -4.f }, { pid::seqTempo, 128.f } },
          "C2 C2 C2a C3 C2 C2 D#2s C2 C2 C2a C2 G2s C2 C2 A#1 C2a" },

        { "16 Creamy Blip Accent Swell",
          { { pid::envMode, 1 }, { pid::oscAShape, 0.0f }, { pid::fltCutoff, 280.f }, { pid::fltRes, 0.72f },
            { pid::fltResMax, 0.9f }, { pid::fenvAmt, 4.2f }, { pid::fenvDecay, 450.f }, { pid::fltAccent, 0.7f },
            { pid::modAccPlus, 1 }, { pid::accFltDecay, 260.f }, { pid::accDecay, 190.f }, { pid::mainDecay, 400.f },
            { pid::ampAccent, 0.5f }, { pid::ampRelease, 60.f }, { pid::bassBoost, 1 }, { pid::volume, -3.f },
            { pid::seqTempo, 125.f } },
          "F1 F1a F1a F1a - F1 G#1 F1a ~ C2s F1 F1a F1a - D#2s F1" },

        { "17 Creamy Blip Rubberduck",
          { { pid::envMode, 1 }, { pid::oscAShape, 0.0f }, { pid::fltCutoff, 320.f }, { pid::fltRes, 0.6f },
            { pid::fenvAmt, 3.4f }, { pid::fenvDecay, 400.f }, { pid::modRubber, 0.65f }, { pid::fltAccent, 0.65f },
            { pid::accDecay, 170.f }, { pid::mainDecay, 380.f }, { pid::ampRelease, 60.f }, { pid::bassBoost, 1 },
            { pid::volume, -5.f }, { pid::seqTempo, 126.f } },
          "G1 G1a G1 G1a - G1 A#1s G1a G1 - G1a D2 G1 G1a F1s G1" },

        { "18 Creamy Blip 7-Pole",
          { { pid::envMode, 1 }, { pid::oscAShape, 0.0f }, { pid::fltSlope, 1 }, { pid::fltCutoff, 260.f },
            { pid::fltRes, 0.45f }, { pid::fenvAmt, 5.0f }, { pid::fenvDecay, 440.f }, { pid::fltAccent, 0.5f },
            { pid::accDecay, 200.f }, { pid::mainDecay, 460.f }, { pid::ampRelease, 70.f }, { pid::bassBoost, 1 },
            { pid::volume, -11.f }, { pid::seqTempo, 123.f } },
          "D1 - D2 D1a - D1 F1 D1 - D1a A1s D1 - C2 D1 D1a" },

        { "19 Creamy Blip Squelch Drive",
          { { pid::envMode, 1 }, { pid::oscAShape, 0.0f }, { pid::fltCutoff, 300.f }, { pid::fltRes, 0.66f },
            { pid::fenvAmt, 4.5f }, { pid::fenvDecay, 360.f }, { pid::fltAccent, 0.6f }, { pid::preDrive, 0.3f },
            { pid::overdrive, 0.12f }, { pid::accDecay, 170.f }, { pid::mainDecay, 360.f }, { pid::ampRelease, 55.f },
            { pid::bassBoost, 1 }, { pid::volume, -8.5f }, { pid::seqTempo, 127.f } },
          "A1 A1a - A1 C2s A1 A1 - A1a G1 A1 - E2s A1a A1 -" },

        { "20 Creamy Blip Sub Pluck",
          { { pid::envMode, 1 }, { pid::oscAShape, 0.0f }, { pid::oscASub, 0.45f }, { pid::fltCutoff, 360.f },
            { pid::fltRes, 0.38f }, { pid::fenvAmt, 4.0f }, { pid::fenvDecay, 260.f }, { pid::fltAccent, 0.5f },
            { pid::accDecay, 120.f }, { pid::mainDecay, 260.f }, { pid::ampRelease, 45.f }, { pid::bassBoost, 1 },
            { pid::volume, -4.f }, { pid::seqTempo, 126.f } },
          "C1a - C2 - C1 C1 - C2s C1a - D#1 - C1 G1 - C1" },

        // ---- v0.1.3: the new effects and the Sustain control ------------------------------------
        { "21 Diode Acid Scream",
          { { pid::fltCutoff, 380.f }, { pid::fltRes, 0.82f }, { pid::fltResMax, 0.9f }, { pid::fenvAmt, 3.4f },
            { pid::fenvDecay, 260.f }, { pid::fltAccent, 0.75f }, { pid::mainDecay, 320.f }, { pid::ampSustain, 0.35f },
            { pid::distOn, 1 }, { pid::distType, 1 }, { pid::distDrive, 0.45f }, { pid::distTone, 0.6f },
            { pid::volume, -10.f }, { pid::seqTempo, 130.f } },
          "A1 A1a A2s A1 C2 A1a G1s A1 A1 E2a A1 D#2s E2 A1a A1 G1" },

        { "22 Ice Chorus Line",
          { { pid::envMode, 1 }, { pid::fltCutoff, 700.f }, { pid::fltRes, 0.35f }, { pid::fenvAmt, 2.6f }, { pid::fenvDecay, 450.f },
            { pid::mainDecay, 500.f }, { pid::ampSustain, 0.25f }, { pid::ampRelease, 180.f }, { pid::oscBLevel, 0.35f }, { pid::oscBFine, 6.f },
            { pid::chorusOn, 1 }, { pid::chorusStyle, 1 }, { pid::chorusRate, 0.5f }, { pid::chorusDepth, 0.55f }, { pid::chorusMix, 0.6f },
            { pid::volume, -9.f }, { pid::seqTempo, 122.f } },
          "E2 - G2 E2a - B1 D2s E2 - G2a A2 - B2s G2 E2 -" },

        { "23 Phased Pluck",
          { { pid::envMode, 1 }, { pid::fltCutoff, 480.f }, { pid::fltRes, 0.55f }, { pid::fenvAmt, 3.8f }, { pid::fenvDecay, 300.f },
            { pid::mainDecay, 280.f }, { pid::ampRelease, 60.f }, { pid::bassBoost, 1 },
            { pid::phaserOn, 1 }, { pid::phaserRate, 0.25f }, { pid::phaserDepth, 0.8f }, { pid::phaserFb, 0.5f }, { pid::phaserMix, 0.8f },
            { pid::volume, 0.f }, { pid::seqTempo, 126.f } },
          "C2 C2a - C3 C2 - D#2s C2 - C2a G2 C2 - A#1 C2a -" },

        // ---- v0.1.4: true stereo (Spread) -----------------------------------------------------
        { "24 Monster Stereo Acid",
          { { pid::fltCutoff, 420.f }, { pid::fltRes, 0.78f }, { pid::fltResMax, 0.9f }, { pid::fenvAmt, 3.4f }, { pid::fenvDecay, 280.f },
            { pid::fltAccent, 0.75f }, { pid::ampAccent, 0.25f }, { pid::mainDecay, 500.f }, { pid::ampSustain, 0.8f }, { pid::bassBoost, 1 }, { pid::ampRelease, 90.f },
            { pid::stereoSpread, 100.f }, { pid::outWidth, 40.f }, { pid::chorusOn, 1 }, { pid::chorusStyle, 2 }, { pid::chorusMix, 0.6f },
            { pid::volume, -7.f }, { pid::seqTempo, 128.f } },
          "A1 A1a A2s E2 A1 G1a A1s A2 C2a A1 D#2s E2 A1 A1 G2as A1" },

        { "25 Twin Phase Drive",
          { { pid::fltCutoff, 520.f }, { pid::fltRes, 0.6f }, { pid::fenvAmt, 3.0f }, { pid::fenvDecay, 320.f }, { pid::oscAShape, 0.4f },
            { pid::ampAccent, 0.25f }, { pid::mainDecay, 500.f }, { pid::ampSustain, 0.7f }, { pid::bassBoost, 1 }, { pid::ampRelease, 120.f }, { pid::distOn, 1 }, { pid::distType, 0 },
            { pid::distDrive, 0.4f }, { pid::stereoSpread, 70.f }, { pid::phaserOn, 1 }, { pid::phaserRate, 0.18f }, { pid::phaserDepth, 0.75f },
            { pid::phaserFb, 0.4f }, { pid::phaserMix, 0.8f }, { pid::volume, -6.f }, { pid::seqTempo, 126.f } },
          "E1 - E2 E1a - E1 G1s E1 E2a - E1 D2s E1 - B1 E1a" },

        { "26 Wide Open Blip",
          { { pid::envMode, 1 }, { pid::oscBLevel, 0.4f }, { pid::oscBFine, 7.f }, { pid::fltCutoff, 640.f }, { pid::fltRes, 0.45f },
            { pid::fenvAmt, 3.6f }, { pid::fenvDecay, 380.f }, { pid::ampAccent, 0.3f }, { pid::mainDecay, 460.f }, { pid::ampSustain, 0.3f }, { pid::bassBoost, 1 }, { pid::ampRelease, 160.f },
            { pid::stereoSpread, 100.f }, { pid::chorusOn, 1 }, { pid::chorusStyle, 1 }, { pid::chorusRate, 0.4f }, { pid::chorusMix, 0.5f },
            { pid::volume, -10.f }, { pid::seqTempo, 124.f } },
          "C2 - D#2 G2a - C2 A#1s C2 - F2a G2 - C3s A#2 G2 -" },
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

float neutralSustain (int envMode, int ampShape) noexcept { return envMode == 1 && ampShape == 0 ? 0.f : 1.f; }

void applyPreset (const FactoryPreset& preset, juce::AudioProcessorValueTreeState& apvts, PatternBank& bank)
{
    resetAllToDefaults (apvts);

    for (auto& [id, value] : preset.params)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));

    auto lists = [&preset] (const char* id)
    {
        return std::any_of (preset.params.begin(), preset.params.end(),
                            [id] (auto& kv) { return juce::String (kv.first) == id; });
    };
    if (! lists (pid::ampSustain))
        if (auto* p = apvts.getParameter (pid::ampSustain))
            p->setValueNotifyingHost (p->convertTo0to1 (neutralSustain ((int) apvts.getRawParameterValue (pid::envMode)->load(),
                                                                        (int) apvts.getRawParameterValue (pid::ampShape)->load())));

    PatternSteps steps;
    const int n = parsePatternText (preset.pattern, steps);
    bank.setPattern (0, steps);
    bank.names[0] = {};

    if (auto* len = apvts.getParameter (pid::seqLength))
        if (! lists (pid::seqLength))
            len->setValueNotifyingHost (len->convertTo0to1 ((float) juce::jlimit (1, kMaxSteps, n)));
    if (auto* pat = apvts.getParameter (pid::seqPattern))
        pat->setValueNotifyingHost (pat->convertTo0to1 (1.f));
}

void applyInitPatch (juce::AudioProcessorValueTreeState& apvts)
{
    resetAllToDefaults (apvts);
}
}
