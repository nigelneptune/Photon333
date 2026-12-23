#pragma once
#include <atomic>
#include <array>
#include <cstdint>
#include <juce_core/juce_core.h>
#include "Parameters.h"

namespace Photon
{
/** One sequencer step. Packed into 32 bits so the whole bank is lock-free atomics. */
struct Step
{
    int  note    = 0;      // 0..11 (C..B)
    int  octave  = 0;      // -2..+2
    bool accent  = false;
    bool slide   = false;
    bool gate    = true;   // false = rest
    int  prob    = 100;    // 0..100 %
    int  ratchet = 1;      // 1..4
    bool tie     = false;  // v0.1.1: sustain the previous note through this step (no retrigger)

    uint32_t pack() const noexcept
    {
        return (uint32_t) (note & 15)
             | (uint32_t) ((octave + 2) & 7) << 4
             | (uint32_t) (accent ? 1 : 0) << 7
             | (uint32_t) (slide ? 1 : 0) << 8
             | (uint32_t) (gate ? 1 : 0) << 9
             | (uint32_t) (prob & 127) << 10
             | (uint32_t) ((ratchet - 1) & 3) << 17
             | (uint32_t) (tie ? 1 : 0) << 19;
    }
    static Step unpack (uint32_t v) noexcept
    {
        Step s;
        s.note    = juce::jlimit (0, 11, (int) (v & 15));
        s.octave  = juce::jlimit (-2, 2, (int) ((v >> 4) & 7) - 2);
        s.accent  = (v >> 7) & 1;
        s.slide   = (v >> 8) & 1;
        s.gate    = (v >> 9) & 1;
        s.prob    = juce::jlimit (0, 100, (int) ((v >> 10) & 127));
        s.ratchet = (int) ((v >> 17) & 3) + 1;
        s.tie     = (v >> 19) & 1;
        return s;
    }
    int midiNote (int transpose = 0) const noexcept { return juce::jlimit (0, 127, 36 + note + 12 * octave + transpose); }
};

using PatternSteps = std::array<Step, kMaxSteps>;

/** 16 patterns x 64 steps, written by UI/state code, read by the audio thread. */
struct PatternBank
{
    std::array<std::array<std::atomic<uint32_t>, kMaxSteps>, kNumPatterns> steps;

    std::array<juce::String, kNumPatterns> names;   // library pattern loaded into each slot (message thread only)

    PatternBank() { clearAll(); }
    Step get (int pat, int idx) const noexcept { return Step::unpack (steps[(size_t) pat][(size_t) idx].load (std::memory_order_relaxed)); }
    void set (int pat, int idx, const Step& s) noexcept { steps[(size_t) pat][(size_t) idx].store (s.pack(), std::memory_order_relaxed); }
    void clearPattern (int pat) noexcept
    {
        Step rest; rest.gate = true;
        for (int i = 0; i < kMaxSteps; ++i) set (pat, i, rest);
    }
    void clearAll() noexcept { for (int p = 0; p < kNumPatterns; ++p) clearPattern (p); }

    PatternSteps getPattern (int pat) const noexcept
    {
        PatternSteps s; for (int i = 0; i < kMaxSteps; ++i) s[(size_t) i] = get (pat, i); return s;
    }
    void setPattern (int pat, const PatternSteps& s) noexcept
    {
        for (int i = 0; i < kMaxSteps; ++i) set (pat, i, s[(size_t) i]);
    }

    /** Raw snapshot of the whole bank (for undo/redo, message thread). */
    using Snapshot = std::array<uint32_t, (size_t) (kNumPatterns * kMaxSteps)>;
    Snapshot snapshot() const noexcept
    {
        Snapshot s {};
        for (int p = 0; p < kNumPatterns; ++p)
            for (int i = 0; i < kMaxSteps; ++i)
                s[(size_t) (p * kMaxSteps + i)] = steps[(size_t) p][(size_t) i].load (std::memory_order_relaxed);
        return s;
    }
    void restore (const Snapshot& s) noexcept
    {
        for (int p = 0; p < kNumPatterns; ++p)
            for (int i = 0; i < kMaxSteps; ++i)
                steps[(size_t) p][(size_t) i].store (s[(size_t) (p * kMaxSteps + i)], std::memory_order_relaxed);
    }

    juce::ValueTree toValueTree() const;
    void fromValueTree (const juce::ValueTree&);
};

struct SeqEvent
{
    enum Type : uint8_t { NoteOn, NoteOff };
    int     sample = 0;
    Type    type   = NoteOff;
    int     note   = 0;
    bool    accent = false, slide = false;
    float   accAmt = 1.f;
};

struct SeqSettings
{
    bool  run = false, hostSync = true;
    float tempo = 125.f, swing = 50.f, remixX = 0.f, remixY = 0.f, humanize = 0.f;
    int   rate = 1, length = 16, pattern = 0, transpose = 0, chain = 1;
    bool  remix = false;
};

struct HostTiming
{
    bool   hasHost = false, playing = false;
    double ppq = 0.0, bpm = 120.0;
};

class Sequencer
{
public:
    static constexpr int kMaxEvents = 256;

    void prepare (double sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept;

    /** Generates note events for this block (sample offsets, time-ordered). Audio-thread safe. */
    int process (int numSamples, const HostTiming& host, const SeqSettings& s,
                 const PatternBank& bank, int keyTranspose, SeqEvent* out) noexcept;

    bool isRunning() const noexcept { return running; }
    double getPpq() const noexcept  { return lastPpqEnd; }

    /** The current X/Y remix of `pattern`, rendered as plain steps (message thread:
        used by "Bake Remix" so the variation can be kept and undone). */
    PatternSteps bakeRemix (const PatternBank&, int pattern, int length, float remixX, float remixY) const noexcept;

    std::atomic<int> uiStep { -1 };       // playing step index for the UI
    std::atomic<int> uiPattern { 0 };     // pattern currently sounding (chain-aware)
    std::atomic<int> remixSeed { 1 };

private:
    struct Resolved { bool play; Step st; int midiNote; };
    Resolved resolve (int64_t g, const SeqSettings& s, const PatternBank& bank, int keyTr) const noexcept;
    double stepStart (int64_t g, double stepLen, double swing) const noexcept;
    int patternFor (int64_t g, const SeqSettings& s) const noexcept;

    double sr = 44100.0, internalPpq = 0.0, lastPpqEnd = -1.0, ppqOrigin = 0.0;
    bool   running = false, noteHeld = false;
    int    basePattern = 0;
};
} // namespace Photon
