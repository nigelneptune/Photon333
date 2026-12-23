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
        if (names[(size_t) p].isNotEmpty()) pt.setProperty ("name", names[(size_t) p], nullptr);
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
        names[(size_t) p] = pt.getProperty ("name").toString();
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

PatternSteps Sequencer::bakeRemix (const PatternBank& bank, int pat, int length, float remixX, float remixY) const noexcept
{
    PatternSteps out = bank.getPattern (pat);
    const int len = juce::jlimit (1, kMaxSteps, length);
    const uint64_t seed = (uint64_t) remixSeed.load (std::memory_order_relaxed);
    for (int idx0 = 0; idx0 < len; ++idx0)
    {
        int idx = idx0;
        if (len > 1 && hash01 ((uint64_t) idx, seed, 1) < remixX)
        {
            const int cand = (idx + 1 + (int) (mix64 ((uint64_t) idx * 31 + seed) % (uint64_t) (len - 1))) % len;
            if (! bank.get (pat, idx).tie && ! bank.get (pat, cand).tie) idx = cand;
        }
        Step st = bank.get (pat, idx);
        if (hash01 ((uint64_t) idx, seed, 3) < remixY)
        {
            const float h = hash01 ((uint64_t) idx, seed, 4);
            if (h < 0.4f)      st.octave = juce::jlimit (-2, 2, st.octave + (hash01 ((uint64_t) idx, seed, 5) < 0.5f ? 1 : -1));
            else if (h < 0.7f) st.accent = ! st.accent;
            else if (h < 0.9f) st.slide  = ! st.slide;
            else               st.gate   = ! st.gate;
        }
        out[(size_t) idx0] = st;
    }
    return out;
}

int Sequencer::patternFor (int64_t g, const SeqSettings& s) const noexcept
{
    const int len   = juce::jlimit (1, kMaxSteps, s.length);
    const int chain = juce::jlimit (1, 8, s.chain);
    const int link  = chain > 1 && g >= 0 ? (int) ((g / len) % chain) : 0;
    return (basePattern + link) % kNumPatterns;
}

Sequencer::Resolved Sequencer::resolve (int64_t g, const SeqSettings& s, const PatternBank& bank, int keyTr) const noexcept
{
    Resolved r { false, {}, 0 };
    if (g < 0) return r;

    const int len = juce::jlimit (1, kMaxSteps, s.length);
    int idx = (int) (g % len);
    const uint64_t seed = (uint64_t) remixSeed.load (std::memory_order_relaxed);

    // Remix X: re-order (step scramble) — deterministic per remix seed. Ties are
    // left in place so sustained notes keep their shape.
    if (s.remix && len > 1 && hash01 ((uint64_t) idx, seed, 1) < s.remixX)
    {
        const int cand = (idx + 1 + (int) (mix64 ((uint64_t) idx * 31 + seed) % (uint64_t) (len - 1))) % len;
        if (! bank.get (patternFor (g, s), idx).tie && ! bank.get (patternFor (g, s), cand).tie) idx = cand;
    }

    Step st = bank.get (patternFor (g, s), idx);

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
    r.midiNote = st.midiNote (s.transpose + keyTr);
    return r;
}

int Sequencer::process (int n, const HostTiming& host, const SeqSettings& s,
                        const PatternBank& bank, int keyTr, SeqEvent* out) noexcept
{
    int count = 0;
    auto emit = [&] (int sample, SeqEvent::Type type, int note, bool acc, bool sl, float accAmt = 1.f)
    {
        if (count < kMaxEvents) out[count++] = { juce::jlimit (0, n - 1, sample), type, note, acc, sl, accAmt };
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

    static constexpr double rateLen[] = { 0.5, 0.25, 1.0 / 6.0, 0.125 };
    const double stepLen = rateLen[juce::jlimit (0, 3, s.rate)];
    const double swing   = juce::jlimit (50.0, 75.0, (double) s.swing);
    const int    len     = juce::jlimit (1, kMaxSteps, s.length);
    const int    cycle   = len * juce::jlimit (1, 8, s.chain);
    const float  human   = juce::jlimit (0.f, 1.f, s.humanize * 0.01f);

    // The host reports its position with tiny rounding errors. Each window therefore starts
    // exactly where the last one ended, so a step on a block boundary is never lost or doubled.
    double winStart = lastPpqEnd;

    if (! running)
    {
        // (Re)start: lock the grid so the downbeat is step 1. With host sync the grid
        // is the host's own bar grid (ppq 0 = bar 1), so starting anywhere lands on the
        // musically correct step; on the internal clock we start at step 1.
        running = true;
        basePattern = s.pattern;
        ppqOrigin = 0.0;
        winStart = ppqStart - ppqPerSample;                      // include a step sitting right on the start
    }
    else if (std::abs (ppqStart - lastPpqEnd) > 1.0e-4)
    {
        // Locate / cycle-loop jump / tempo-map discontinuity: release the held note
        // so nothing hangs, then continue sample-accurately from the new position.
        if (noteHeld) emit (0, SeqEvent::NoteOff, 0, false, false);
        winStart = ppqStart - ppqPerSample;
    }

    auto inBlock  = [&] (double t) { return t >= winStart && t < ppqEnd; };
    auto toSample = [&] (double t) { return (int) std::floor ((t - ppqStart) / ppqPerSample + 1.0e-3); };

    const double rel0 = winStart - ppqOrigin, rel1 = ppqEnd - ppqOrigin;
    const int64_t gFirst = std::max<int64_t> (0, (int64_t) std::floor (rel0 / stepLen) - 1);
    const int64_t gLast  = (int64_t) std::floor (rel1 / stepLen) + 1;

    for (int64_t g = gFirst; g <= gLast; ++g)
    {
        const double t0 = ppqOrigin + stepStart (g, stepLen, swing);
        const double t1 = ppqOrigin + stepStart (g + 1, stepLen, swing);

        if (inBlock (t0))
        {
            if (g % cycle == 0 && basePattern != s.pattern)
                basePattern = s.pattern;                         // cued pattern change at the loop point
            uiStep.store ((int) (g % len), std::memory_order_relaxed);
            uiPattern.store (patternFor (g, s), std::memory_order_relaxed);
        }

        const auto R = resolve (g, s, bank, keyTr);
        if (! R.play)
        {
            if (inBlock (t0) && noteHeld) emit (toSample (t0), SeqEvent::NoteOff, 0, false, false);
            continue;
        }

        const auto prev = resolve (g - 1, s, bank, keyTr);
        const auto next = resolve (g + 1, s, bank, keyTr);
        const bool continuation = R.st.tie && prev.play;          // tied: sustain, no retrigger
        const bool slideIn = prev.play && prev.st.slide;
        const bool holdOut = next.play && (R.st.slide || next.st.tie);

        // humanise: deterministic per absolute step, so lookahead and replay agree
        const double jitter = human > 0.f && g % len != 0
                            ? (double) (hash01 ((uint64_t) g, 0x5EEDu, 11) - 0.5f) * 2.0 * human * 0.07 * stepLen
                            : 0.0;
        const float accAmt = 1.f - human * 0.35f * hash01 ((uint64_t) g, 0xACCEu, 12);

        if (continuation)
        {
            if (! holdOut)
            {
                const double off = t0 + (t1 - t0) * 0.5;
                if (inBlock (off)) emit (toSample (off), SeqEvent::NoteOff, R.midiNote, false, false);
            }
            continue;
        }

        const int    N   = juce::jlimit (1, 4, R.st.ratchet);
        const double sub = (t1 - t0) / N;

        for (int r = 0; r < N; ++r)
        {
            const double on = t0 + r * sub + (r == 0 ? jitter : 0.0);
            const bool last = (r == N - 1);
            if (inBlock (on))
                emit (toSample (on), SeqEvent::NoteOn, R.midiNote, R.st.accent, r == 0 && slideIn, accAmt);

            if (last && holdOut) continue;                       // gate held into the next (slid/tied) step
            const double off = t0 + r * sub + sub * ((last && R.st.slide) ? 0.98 : 0.5);
            if (inBlock (off))
                emit (toSample (off), SeqEvent::NoteOff, R.midiNote, false, false);
        }
    }

    if (! useHost) internalPpq = ppqEnd;
    lastPpqEnd = ppqEnd;
    return count;
}
} // namespace Photon
