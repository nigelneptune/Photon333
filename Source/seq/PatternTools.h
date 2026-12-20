#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "Sequencer.h"

// Message-thread pattern utilities (allocate freely; never call from processBlock).
namespace Photon
{
/** Pattern text: space-separated tokens, one per step.
      "-"            rest
      "~"            tie: sustain the previous note through this step
      "C2" "D#3"     note + octave (2 = base octave, valid 0..4)
      flags after the note:  a = accent, s = slide, r2..r4 = ratchet, p<0-100> = probability
    Ratchet/probability may also be written as separate words ("C2 r2 p70").
    Returns the number of steps written; unwritten steps are rests. */
int parsePatternText (const juce::String& text, PatternSteps& out);

/** Writes an FR-777 legacy 32-byte pattern into steps (16 steps). Returns 16. */
int fromLegacy777 (const uint8_t* pattern32, PatternSteps& out);

struct RndOptions
{
    int   scale = 2;          // index into rndScaleIntervals()
    int   root = 9;           // 0 = C
    float density = 0.7f;     // gate density 0..1
    float accent = 0.22f, slide = 0.14f, tie = 0.08f;
};
/** Generates a fresh, musical random line over `length` steps (step 1 always plays the root). */
void randomize (PatternSteps& p, int length, const RndOptions&, juce::Random&);

/** Rotate the first `length` steps by `by` (negative = left). */
void rotate (PatternSteps& p, int length, int by);

/** Renders one loop of a pattern as a type-1 MIDI file (960 PPQ).
    Ties extend notes, slides overlap the next note slightly, accents are velocity 120. */
juce::MidiFile toMidiFile (const PatternSteps& p, int length, int rate, int transpose, float swingPct);

/** Bounded undo/redo of the whole pattern bank (message thread). */
class PatternHistory
{
public:
    static constexpr size_t kLimit = 64;
    void push (const PatternBank::Snapshot& before);       // call BEFORE mutating
    bool undo (PatternBank& bank);
    bool redo (PatternBank& bank);
    bool canUndo() const noexcept { return ! undoStack.empty(); }
    bool canRedo() const noexcept { return ! redoStack.empty(); }
    void clear() { undoStack.clear(); redoStack.clear(); }
private:
    std::vector<PatternBank::Snapshot> undoStack, redoStack;
};
}
