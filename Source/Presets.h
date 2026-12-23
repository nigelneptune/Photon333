#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "seq/PatternTools.h"

namespace Photon
{
/** A read-only factory patch. Values are in real-world units; anything not listed
    is reset to its default (so every factory preset starts at 0 dB Output Boost). */
struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> params;
    const char* pattern;                                 // see parsePatternText()
};

const std::vector<FactoryPreset>& factoryPresets();

/** The sound a fresh instance opens with: "01 Neptune Saw Blip". */
inline constexpr int kDefaultProgram = 0;

/** v0.1.3 put two presets in front of the list: add this to a preset number saved earlier. */
inline constexpr int kPresetShift013 = 2;

/** The Amp Sustain that leaves an envelope mode / amp shape sounding as it did before the
    control existed: 777 Blip + Envelope decays to nothing, everything else holds. */
float neutralSustain (int envMode, int ampShape) noexcept;

/** Resets every parameter to default (except Run / Host Sync), applies the preset and
    writes its pattern into pattern slot 1. Message thread. */
void applyPreset (const FactoryPreset&, juce::AudioProcessorValueTreeState&, PatternBank&);

/** Init Patch (Dry): defaults, 0 dB boost, no width, no drive. Message thread. */
void applyInitPatch (juce::AudioProcessorValueTreeState&);
}
