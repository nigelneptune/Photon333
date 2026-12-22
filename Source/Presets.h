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

/** The sound a fresh instance opens with: "11 Creamy Blip" (first of the v0.1.2 pack).
    The pack is appended after the original ten so saved program numbers never shift. */
inline constexpr int kDefaultProgram = 10;

/** Resets every parameter to default (except Run / Host Sync), applies the preset and
    writes its pattern into pattern slot 1. Message thread. */
void applyPreset (const FactoryPreset&, juce::AudioProcessorValueTreeState&, PatternBank&);

/** Init Patch (Dry): defaults, 0 dB boost, no width, no drive. Message thread. */
void applyInitPatch (juce::AudioProcessorValueTreeState&);
}
