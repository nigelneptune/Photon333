#include "PatternTools.h"
#include "Syx777.h"

namespace Photon
{
int parsePatternText (const juce::String& text, PatternSteps& out)
{
    Step rest; rest.gate = false;
    out.fill (rest);

    auto words = juce::StringArray::fromTokens (text, " ", "");
    words.removeEmptyStrings();

    // fold stand-alone "r2"/"p70" modifiers onto the previous note token
    juce::StringArray tokens;
    for (auto& w : words)
    {
        const bool modifier = (w.startsWith ("r") || w.startsWith ("p")) && w.length() > 1
                              && juce::CharacterFunctions::isDigit (w[1]);
        if (modifier && tokens.size() > 0 && tokens[tokens.size() - 1] != "-" && tokens[tokens.size() - 1] != "~")
            tokens.set (tokens.size() - 1, tokens[tokens.size() - 1] + w);
        else
            tokens.add (w);
    }

    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int i = 0;
    Step last;
    bool haveLast = false;
    for (auto tok : tokens)
    {
        if (i >= kMaxSteps) break;
        if (tok == "-") { out[(size_t) i++] = rest; haveLast = false; continue; }
        if (tok == "~")
        {
            if (! haveLast) { out[(size_t) i++] = rest; continue; }   // nothing to sustain
            Step t = last;
            t.gate = true; t.tie = true; t.accent = false; t.slide = false; t.ratchet = 1; t.prob = 100;
            out[(size_t) i++] = t;
            continue;
        }

        Step st;
        const int noteLen = (tok.length() > 1 && tok[1] == '#') ? 2 : 1;
        const auto name = tok.substring (0, noteLen).toUpperCase();
        for (int n = 0; n < 12; ++n) if (name == names[n]) st.note = n;
        st.octave = juce::jlimit (-2, 2, tok.substring (noteLen, noteLen + 1).getIntValue() - 2);

        const auto flags = tok.substring (noteLen + 1);
        for (int c = 0; c < flags.length(); ++c)
        {
            const auto ch = flags[c];
            if (ch == 'a') st.accent = true;
            else if (ch == 's') st.slide = true;
            else if (ch == 'r') st.ratchet = juce::jlimit (1, 4, flags.substring (c + 1, c + 2).getIntValue());
            else if (ch == 'p') { st.prob = juce::jlimit (0, 100, flags.substring (c + 1).getIntValue()); break; }
        }
        out[(size_t) i++] = st;
        last = st; haveLast = true;
    }
    return i;
}

int fromLegacy777 (const uint8_t* p, PatternSteps& out)
{
    Step rest; rest.gate = false;
    out.fill (rest);
    for (int s = 0; s < syx777::kStepsPerPattern; ++s)
    {
        const auto l = syx777::decodeStep (p, s);
        Step st;
        st.gate   = l.gate;
        st.accent = l.accent;
        st.slide  = l.slide;
        // 777 pitch 0 = C1 on the hardware; we place it on our base "C2" (MIDI 36) register.
        int oct = l.pitch / 12;
        while (oct > 2) oct -= 1;                 // fold anything above our +2 range down
        st.note = l.pitch % 12;
        st.octave = juce::jlimit (-2, 2, oct);
        out[(size_t) s] = st;
    }
    return syx777::kStepsPerPattern;
}

void randomize (PatternSteps& p, int length, const RndOptions& o, juce::Random& rng)
{
    length = juce::jlimit (1, kMaxSteps, length);
    const auto& iv = rndScaleIntervals (o.scale);
    auto pick = [&] (int degreeBias)
    {
        // weighted toward root / fifth, mostly base octave, some +1, rare -1
        int deg = rng.nextFloat() < 0.35f ? 0 : rng.nextInt ((int) iv.size());
        deg = juce::jlimit (0, (int) iv.size() - 1, deg + degreeBias);
        int semis = o.root + iv[(size_t) deg];
        int oct = 0;
        const float r = rng.nextFloat();
        if (r < 0.22f) oct = 1; else if (r < 0.28f) oct = -1;
        Step st; st.note = semis % 12; st.octave = juce::jlimit (-2, 2, oct + semis / 12);
        return st;
    };

    Step prev;
    bool prevGate = false;
    for (int i = 0; i < length; ++i)
    {
        const bool downbeat = (i % 4) == 0;
        const float d = juce::jlimit (0.f, 1.f, o.density + (downbeat ? 0.2f : 0.f));
        Step st;
        if (i == 0)
        {
            st = Step {}; st.note = o.root % 12; st.octave = 0; st.gate = true;
            st.accent = rng.nextFloat() < 0.5f;
        }
        else if (prevGate && rng.nextFloat() < o.tie)
        {
            st = prev; st.tie = true; st.accent = false; st.slide = false; st.ratchet = 1;
        }
        else if (rng.nextFloat() < d)
        {
            st = pick (0);
            st.gate = true;
            st.accent = rng.nextFloat() < o.accent * (downbeat ? 1.4f : 0.9f);
            st.slide  = rng.nextFloat() < o.slide;
            if (rng.nextFloat() < 0.05f) st.ratchet = 2;
        }
        else
        {
            st = pick (0); st.gate = false;
        }
        p[(size_t) i] = st;
        prev = st; prevGate = st.gate;
    }
}

void rotate (PatternSteps& p, int length, int by)
{
    length = juce::jlimit (1, kMaxSteps, length);
    by = ((by % length) + length) % length;
    if (by == 0) return;
    // positive = right
    std::rotate (p.begin(), p.begin() + (length - by), p.begin() + length);
}

juce::MidiFile toMidiFile (const PatternSteps& p, int length, int rate, int transpose, float swingPct)
{
    constexpr int ppq = 960;
    static constexpr double rateQ[] = { 0.5, 0.25, 1.0 / 6.0, 0.125 };
    const double stepQ = rateQ[juce::jlimit (0, 3, rate)];
    length = juce::jlimit (1, kMaxSteps, length);
    const double swing = juce::jlimit (50.0, 75.0, (double) swingPct);

    auto stepTick = [&] (int i)
    {
        const double off = (i & 1) ? (swing / 50.0 - 1.0) * stepQ : 0.0;
        return (int) std::lround (((double) i * stepQ + off) * ppq);
    };

    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "Neptune Photon 333 pattern"), 0);
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (500000), 0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0);

    for (int i = 0; i < length; ++i)
    {
        const auto& st = p[(size_t) i];
        if (! st.gate || st.tie) continue;
        const int note = st.midiNote (transpose);
        const auto vel = (juce::uint8) (st.accent ? 120 : 90);

        // extend through ties
        int last = i;
        while (last + 1 < length && p[(size_t) last + 1].gate && p[(size_t) last + 1].tie) ++last;
        const bool slideOut = p[(size_t) last].slide && last + 1 < length && p[(size_t) last + 1].gate;

        const int start = stepTick (i);
        const int stepEnd = stepTick (last + 1);
        const int lastLen = stepTick (last + 1) - stepTick (last);

        if (st.ratchet > 1 && last == i)
        {
            const int sub = (stepEnd - start) / st.ratchet;
            for (int r = 0; r < st.ratchet; ++r)
            {
                const int on = start + r * sub;
                seq.addEvent (juce::MidiMessage::noteOn (1, note, vel), on);
                seq.addEvent (juce::MidiMessage::noteOff (1, note), on + sub / 2);
            }
            continue;
        }

        const int end = slideOut ? stepEnd + lastLen / 8                         // overlap -> legato/portamento
                                 : stepTick (last) + lastLen / 2;                 // 50 % gate on the final step
        seq.addEvent (juce::MidiMessage::noteOn (1, note, vel), start);
        seq.addEvent (juce::MidiMessage::noteOff (1, note), juce::jmax (start + 1, end));
    }
    seq.addEvent (juce::MidiMessage::endOfTrack(), stepTick (length));
    seq.updateMatchedPairs();
    seq.sort();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (ppq);
    mf.addTrack (seq);
    return mf;
}

void PatternHistory::push (const PatternBank::Snapshot& before)
{
    undoStack.push_back (before);
    if (undoStack.size() > kLimit) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

bool PatternHistory::undo (PatternBank& bank)
{
    if (undoStack.empty()) return false;
    redoStack.push_back (bank.snapshot());
    bank.restore (undoStack.back());
    undoStack.pop_back();
    return true;
}

bool PatternHistory::redo (PatternBank& bank)
{
    if (redoStack.empty()) return false;
    undoStack.push_back (bank.snapshot());
    bank.restore (redoStack.back());
    redoStack.pop_back();
    return true;
}
}
