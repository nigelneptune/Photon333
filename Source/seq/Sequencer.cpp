#include "Sequencer.h"
#include <cmath>

namespace Photon
{
// ---------------------------------------------------------------------------
//  Pattern bank <-> ValueTree (message thread only)
// ---------------------------------------------------------------------------
juce::ValueTree PatternBank::toValueTree() const
{
    juce::ValueTree t ("PATTERNS");
    for (int p = 0; p < kNumPatterns; ++p)
    {
        juce::StringArray words;
        for (int i = 0; i < kMaxSteps; ++i)
            words.add (juce::String::toHexString ((int) steps[(size_t) p][(size_t) i].load()));
        juce::ValueTree pt ("PAT");
        pt.setProperty ("index", p, nullptr);
        pt.setProperty ("steps", words.joinIntoString (" "), nullptr);
        t.appendChild (pt, nullptr);
    }
    return t;
}

void PatternBank::fromValueTree (const juce::ValueTree& t)
{
    if (! t.hasType ("PATTERNS")) return;
    for (auto pt : t)
    {
        const int p = (int) pt.getProperty ("index", -1);
        if (p < 0 || p >= kNumPatterns) continue;
        auto words = juce::StringArray::fromTokens (pt.getProperty ("steps").toString(), " ", "");
        for (int i = 0; i < kMaxSteps && i < words.size(); ++i)
            steps[(size_t) p][(size_t) i].store ((uint32_t) words[i].getHexValue32());
    }
}

// ---------------------------------------------------------------------------
//  Deterministic hashing: probability and Remix mutations are repeatable for a
//  given step/seed, so lookahead (slide/tie decisions) always agrees with playback.
// ---------------------------------------------------------------------------
static uint64_t mix64 (uint64_t x) noexcept
{
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}
static float hash01 (uint64_t a, uint64_t b, uint64_t salt) noexcept
{
    return (float) (mix64 (a * 0x100000001B3ull ^ mix64 (b + salt * 7919u)) >> 40) * (1.f / 16777216.f);
}

void Sequencer::reset() noexcept
{
    internalPpq = 0.0; lastPpqEnd = -1.0;
    running = false; noteHeld = false;
    uiStep.store (-1);
}

double Sequencer::stepStart (int64_t g, double stepLen, double swing) const noexcept
{
    // Swing delays every odd step: at 50 % straight, at 75 % a hard dotted shuffle.
    const double off = (g & 1) ? (swing / 50.0 - 1.0) * stepLen : 0.0;
    return (double) g * stepLen + off;
}

Sequencer::Resolved Sequencer::resolve (int64_t g, const SeqSettings& s, const PatternBank& bank, int keyTr) const noexcept
{
    Resolved r { false, {}, 0 };
    if (g < 0) return r;

    const int len = juce::jlimit (1, kMaxSteps, s.length);
    int idx = (int) (g % len);
    const uint64_t seed = (uint64_t) remixSeed.load (std::memory_order_relaxed);

    // Remix X: re-order (step scramble) — deterministic per remix seed.
    if (s.remix && len > 1 && hash01 ((uint64_t) idx, seed, 1) < s.remixX)
        idx = (idx + 1 + (int) (mix64 ((uint64_t) idx * 31 + seed) % (uint64_t) (len - 1))) % len;

    Step st = bank.get (activePattern, idx);

    // Remix Y: articulation / register mutation.
    if (s.remix && hash01 ((uint64_t) idx, seed, 3) < s.remixY)
    {
        const float h = hash01 ((uint64_t) idx, seed, 4);
        if (h < 0.4f)      st.octave = juce::jlimit (-2, 2, st.octave + (hash01 ((uint64_t) idx, seed, 5) < 0.5f ? 1 : -1));
        else if (h < 0.7f) st.accent = ! st.accent;
        else if (h < 0.9f) st.slide  = ! st.slide;
        else               st.gate   = ! st.gate;
    }

    if (! st.gate) return r;
    if (st.prob < 100 && hash01 ((uint64_t) g, 0xC0FFEEu, 9) * 100.f >= (float) st.prob) return r;

    r.play = true;
    r.st = st;
    r.midiNote = juce::jlimit (0, 127, 36 + st.note + 12 * st.octave + s.transpose + keyTr);
    return r;
}

int Sequencer::process (int n, const HostTiming& host, const SeqSettings& s,
                        const PatternBank& bank, int keyTr, SeqEvent* out) noexcept
{
    int count = 0;
    auto emit = [&] (int sample, SeqEvent::Type type, int note, bool acc, bool sl)
    {
        if (count < kMaxEvents) out[count++] = { juce::jlimit (0, n - 1, sample), type, note, acc, sl };
        noteHeld = (type == SeqEvent::NoteOn);
    };

    const bool useHost = s.hostSync && host.hasHost;
    const bool play    = s.run && (useHost ? host.playing : true);

    if (! play)
    {
        if (running && noteHeld) emit (0, SeqEvent::NoteOff, 0, false, false);
        running = false; internalPpq = 0.0; lastPpqEnd = -1.0;
        uiStep.store (-1, std::memory_order_relaxed);
        return count;
    }

    const double bpm = juce::jlimit (20.0, 400.0, useHost ? host.bpm : (double) s.tempo);
    const double ppqPerSample = bpm / 60.0 / sr;
    const double ppqStart = useHost ? host.ppq : internalPpq;
    const double ppqEnd   = ppqStart + n * ppqPerSample;

    if (! running)
    {
        running = true;
        activePattern = s.pattern;
    }
    else if (std::abs (ppqStart - lastPpqEnd) > 1.0e-4)
    {
        if (noteHeld) emit (0, SeqEvent::NoteOff, 0, false, false);   // locate / loop jump
    }

    static constexpr double rateLen[] = { 0.5, 0.25, 1.0 / 6.0, 0.125 };
    const double stepLen = rateLen[juce::jlimit (0, 3, s.rate)];
    const double swing   = juce::jlimit (50.0, 75.0, (double) s.swing);
    const int    len     = juce::jlimit (1, kMaxSteps, s.length);

    auto inBlock  = [&] (double t) { return t >= ppqStart && t < ppqEnd; };
    auto toSample = [&] (double t) { return (int) ((t - ppqStart) / ppqPerSample); };

    const int64_t gFirst = std::max<int64_t> (0, (int64_t) std::floor (ppqStart / stepLen) - 1);
    const int64_t gLast  = (int64_t) std::floor (ppqEnd / stepLen);

    for (int64_t g = gFirst; g <= gLast; ++g)
    {
        const double t0 = stepStart (g, stepLen, swing);
        const double t1 = stepStart (g + 1, stepLen, swing);

        if (inBlock (t0))
        {
            if (g % len == 0 && activePattern != s.pattern)
                activePattern = s.pattern;                       // cued pattern change at the loop point
            uiStep.store ((int) (g % len), std::memory_order_relaxed);
        }

        const auto R = resolve (g, s, bank, keyTr);
        if (! R.play)
        {
            if (inBlock (t0) && noteHeld) emit (toSample (t0), SeqEvent::NoteOff, 0, false, false);
            continue;
        }

        const auto prev = resolve (g - 1, s, bank, keyTr);
        const auto next = resolve (g + 1, s, bank, keyTr);
        const bool slideIn = prev.play && prev.st.slide;
        const bool tieOut  = R.st.slide && next.play;

        const int    N   = juce::jlimit (1, 4, R.st.ratchet);
        const double sub = (t1 - t0) / N;

        for (int r = 0; r < N; ++r)
        {
            const double on = t0 + r * sub;
            const bool last = (r == N - 1);
            if (inBlock (on))
                emit (toSample (on), SeqEvent::NoteOn, R.midiNote, R.st.accent, r == 0 && slideIn);

            if (last && tieOut) continue;                        // gate held into the next (slid) step
            const double off = on + sub * ((last && R.st.slide) ? 0.98 : 0.5);
            if (inBlock (off))
                emit (toSample (off), SeqEvent::NoteOff, R.midiNote, false, false);
        }
    }

    uiPattern.store (activePattern, std::memory_order_relaxed);
    if (! useHost) internalPpq = ppqEnd;
    lastPpqEnd = ppqEnd;
    return count;
}
} // namespace Photon
