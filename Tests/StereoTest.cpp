// True stereo: mono until asked, wide when asked, solid when folded back to mono, and no clicks
// on the way. Also drives the monitor and the value editor the way a mouse would.
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Parameters.h"
#include "gui/Monitor.h"
#include "gui/InlineValueEditor.h"
#include <cstdio>
#include <cmath>

namespace
{
constexpr double sr = 48000.0;
constexpr int block = 256;

bool report (bool ok, const juce::String& text) { std::printf ("%s stereo: %s\n", ok ? "ok  " : "FAIL", text.toRawUTF8()); return ok; }

void set (PhotonProcessor& p, const char* id, float plain)
{
    if (auto* rp = p.apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (plain));
}
float get (PhotonProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }

struct Take { std::vector<float> l, r; };
using Settings = std::vector<std::pair<const char*, float>>;

/** Plays the default preset. `change` is called before every block with the block number. */
Take play (const Settings& settings, double seconds, const std::function<void (PhotonProcessor&, int)>& change = {}, int channels = 2)
{
    PhotonProcessor p;
    p.loadPreset (0);
    set (p, pid::seqSync, 0.f); set (p, pid::seqRun, 1.f); set (p, pid::outLimiter, 0.f); set (p, pid::oscDrift, 0.f);
    for (auto& [id, v] : settings) set (p, id, v);
    if (channels == 1)
    {
        juce::AudioProcessor::BusesLayout mono;
        mono.outputBuses.add (juce::AudioChannelSet::mono());
        if (! p.setBusesLayout (mono)) return {};
        p.setRateAndBufferSizeDetails (sr, block);
    }
    else p.setPlayConfigDetails (0, 2, sr, block);
    p.prepareToPlay (sr, block);
    juce::AudioBuffer<float> buf (channels, block);
    juce::MidiBuffer midi;
    Take t;
    for (int b = 0; b < (int) (sr * seconds / block); ++b)
    {
        if (change) change (p, b);
        buf.clear();
        p.processBlock (buf, midi);
        t.l.insert (t.l.end(), buf.getReadPointer (0), buf.getReadPointer (0) + block);
        t.r.insert (t.r.end(), buf.getReadPointer (channels - 1), buf.getReadPointer (channels - 1) + block);
    }
    return t;
}

double rms (const std::vector<float>& v) { double s = 0; for (float x : v) s += (double) x * x; return std::sqrt (s / (double) juce::jmax ((size_t) 1, v.size())); }
double db (double x) { return 20.0 * std::log10 (juce::jmax (x, 1.0e-9)); }
std::vector<float> mix (const Take& t, float r) { auto o = t.l; for (size_t i = 0; i < o.size(); ++i) o[i] = 0.5f * (o[i] + r * t.r[i]); return o; }
std::vector<float> low (std::vector<float> v)            // below about 60 Hz
{
    for (int pass = 0; pass < 3; ++pass)
    {
        Photon::dsp::OnePoleLP f; f.setCutoff (60.f, (float) sr);
        for (auto& x : v) x = f.process (x);
    }
    return v;
}
float maxDiff (const std::vector<float>& a, const std::vector<float>& b)
{
    float m = 0.f; for (size_t i = 0; i < a.size(); ++i) m = juce::jmax (m, std::abs (a[i] - b[i])); return m;
}
float biggestStep (const std::vector<float>& v)
{
    float m = 0.f; for (size_t i = 1; i < v.size(); ++i) m = juce::jmax (m, std::abs (v[i] - v[i - 1])); return m;
}
double correlation (const Take& t)
{
    double ab = 0, aa = 0, bb = 0;
    for (size_t i = 0; i < t.l.size(); ++i) { ab += (double) t.l[i] * t.r[i]; aa += (double) t.l[i] * t.l[i]; bb += (double) t.r[i] * t.r[i]; }
    return ab / std::sqrt (juce::jmax (aa * bb, 1.0e-20));
}
juce::MouseEvent mouse (juce::Component& c, juce::Component& origin, juce::Point<float> pos, juce::Point<float> down)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), pos, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier),
             1.f, 0.f, 0.f, 0.f, 0.f, &c, &origin, now, down, now, 1, pos != down };
}
}

bool runStereoTests()
{
    bool ok = true;
    std::printf ("\nStereo\n");

    const auto dry = play ({}, 4.0);
    ok &= report (rms (dry.l) > 1.0e-3 && maxDiff (dry.l, dry.r) == 0.f, "default patch is exactly mono");

    struct Case { const char* name; Settings s; double minSide; };
    const std::vector<Case> cases {
        { "Spread 100",       { { pid::stereoSpread, 100.f } }, -14.0 },
        { "Spread 100 Eco",   { { pid::stereoSpread, 100.f }, { pid::osMode, 0.f } }, -14.0 },
        { "Chorus Classic",   { { pid::chorusOn, 1.f } }, -20.0 },
        { "Chorus Ensemble",  { { pid::chorusOn, 1.f }, { pid::chorusStyle, 1.f } }, -20.0 },
        { "Chorus Wide",      { { pid::chorusOn, 1.f }, { pid::chorusStyle, 2.f } }, -20.0 },
        { "Chorus Tight",     { { pid::chorusOn, 1.f }, { pid::chorusStyle, 3.f } }, -20.0 },
        { "Phaser",           { { pid::phaserOn, 1.f } }, -20.0 },
        { "Width 100",        { { pid::outWidth, 100.f } }, -14.0 },
        { "everything",       { { pid::stereoSpread, 100.f }, { pid::chorusOn, 1.f }, { pid::phaserOn, 1.f }, { pid::outWidth, 100.f } }, -10.0 } };
    for (auto& c : cases)
    {
        const auto t = play (c.s, 6.0);
        const auto mid = mix (t, 1.f), side = mix (t, -1.f);
        const double wide = db (rms (side) / rms (mid)), lean = db (rms (t.l) / rms (t.r));
        const double fold = db (rms (mid) / rms (dry.l)), bass = db (rms (low (side)) / rms (low (mid)));
        const bool good = wide > c.minSide && std::abs (lean) < 1.5 && fold > -4.0 && fold < 4.0 && bass < -14.0;
        ok &= report (good, juce::String (c.name) + ": side " + juce::String (wide, 1) + " dB, L-R balance " + juce::String (lean, 1)
                                + " dB, folded to mono " + juce::String (fold, 1) + " dB, bass side " + juce::String (bass, 1)
                                + " dB, correlation " + juce::String (correlation (t), 2));
    }

    for (float quality : { 1.f, 0.f })
    {
        const auto t = play ({ { pid::stereoSpread, 1.f }, { pid::osMode, quality } }, 3.0);
        ok &= report (correlation (t) > 0.98, juce::String (quality > 0.5f ? "HQ" : "Eco") + ": both sides are time-aligned");
    }

    const auto wide = play ({ { pid::outWidth, 100.f } }, 3.0), narrow = play ({}, 3.0);
    ok &= report (maxDiff (mix (wide, 1.f), mix (narrow, 1.f)) < 1.0e-4f, "Width never changes the mono fold-down");

    const auto bypassed = play ({ { pid::chorusOn, 1.f }, { pid::phaserOn, 1.f }, { pid::distOn, 1.f }, { pid::fxTrim, -12.f }, { pid::fxBypass, 1.f } }, 4.0);
    ok &= report (maxDiff (bypassed.l, dry.l) == 0.f && maxDiff (bypassed.r, dry.r) == 0.f, "FX Bypass gives back the dry patch exactly");

    const auto monoBus = play ({ { pid::stereoSpread, 100.f } }, 4.0, {}, 1);
    ok &= report (monoBus.l.size() == dry.l.size() && maxDiff (monoBus.l, dry.l) < 1.0e-6f, "mono track plays the centred voice");

    // Spread switched on and off over and over while playing
    const auto toggled = play ({}, 6.0, [] (PhotonProcessor& p, int b)
    {
        if (b % 40 == 20 && b < 900) set (p, pid::stereoSpread, (b / 40) % 2 == 0 ? 100.f : 0.f);
        if (b == 900) set (p, pid::stereoSpread, 0.f);
    });
    const auto spread = play ({ { pid::stereoSpread, 100.f } }, 6.0);
    const float limit = 1.25f * juce::jmax (biggestStep (dry.l), biggestStep (spread.l), biggestStep (spread.r));
    const float step = juce::jmax (biggestStep (toggled.l), biggestStep (toggled.r));
    float tail = 0.f;
    for (size_t i = (size_t) 950 * block; i < toggled.l.size(); ++i) tail = juce::jmax (tail, std::abs (toggled.l[i] - toggled.r[i]));
    ok &= report (step <= limit && tail == 0.f, "turning Spread on and off is click-free (biggest step " + juce::String (step, 3)
                                                    + ", allowed " + juce::String (limit, 3) + ") and ends in mono");

    // ---- mouse ----------------------------------------------------------------------------------
    {
        PhotonProcessor p;
        Photon::WaveMonitor m (p);
        m.setBounds (0, 0, 232, 108);
        p.setMonitorTarget (1);
        const juce::Point<float> from (170.f, 70.f), to (185.f, 50.f);
        const float fd = get (p, pid::fenvDecay), fs = get (p, pid::fenvSustain), ad = get (p, pid::mainDecay), as = get (p, pid::ampSustain);
        m.mouseDown (mouse (m, m, from, from));
        m.mouseDrag (mouse (m, m, to, from));
        m.mouseUp (mouse (m, m, to, from));
        const bool moved = get (p, pid::fenvDecay) > fd + 1.f && get (p, pid::fenvSustain) > fs + 0.05f;
        ok &= report (moved && get (p, pid::mainDecay) == ad && get (p, pid::ampSustain) == as, "monitor: dragging the Filter curve edits only the filter envelope");
    }
    {
        PhotonProcessor p;
        set (p, pid::fltCutoff, 500.f);
        juce::Component window, elsewhere;
        window.setBounds (0, 0, 300, 100);
        Neptune::InlineValueEditor ed (*p.apvts.getParameter (pid::fltCutoff));
        ed.setBounds (10, 10, 80, 16); elsewhere.setBounds (150, 10, 80, 60);
        window.addAndMakeVisible (ed); window.addAndMakeVisible (elsewhere);
        auto attempt = [&] (const char* typed)
        {
            ed.beginEdit();
            for (auto* c : ed.getChildren())
                if (auto* box = dynamic_cast<juce::TextEditor*> (c); box != nullptr && typed != nullptr) box->setText (typed, false);
            ed.mouseDown (mouse (ed, ed, { 5.f, 5.f }, { 5.f, 5.f }));                  // inside: stays open
            const bool stayed = ed.isEditing();
            ed.mouseDown (mouse (elsewhere, elsewhere, { 5.f, 5.f }, { 5.f, 5.f }));     // elsewhere: closes
            juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
            return stayed && ! ed.isEditing();
        };
        bool good = attempt (nullptr) && std::abs (get (p, pid::fltCutoff) - 500.f) < 0.5f;
        good = attempt ("abc") && std::abs (get (p, pid::fltCutoff) - 500.f) < 0.5f && good;
        good = attempt ("") && std::abs (get (p, pid::fltCutoff) - 500.f) < 0.5f && good;
        good = attempt ("2.5k") && std::abs (get (p, pid::fltCutoff) - 2500.f) < 2.f && good;
        ok &= report (good, "value editor: clicking away closes it, keeps a new value, ignores an empty or unreadable one");
    }
    return ok;
}