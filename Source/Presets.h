#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "seq/Sequencer.h"

namespace Photon
{
struct FactoryPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> params;   // real-world units
    const char* pattern;                                 // see parsePattern()
};

const std::vector<FactoryPreset>& factoryPresets();

/** Pattern text: space-separated tokens, one per step.
      "-"            rest
      "C2" "D#3"     note + octave (2 = base octave, valid 0..4)
      flags after the note:  a = accent, s = slide, r2..r4 = ratchet, p<0-100> = probability
    e.g. "A1a C2s C2 -  D#2as r3 G2p50"                                          */
int parsePattern (const juce::String& text, PatternBank& bank, int patternIndex);

/** Resets every parameter to default, then applies the preset (message thread). */
void applyPreset (const FactoryPreset&, juce::AudioProcessorValueTreeState&, PatternBank&);
}
