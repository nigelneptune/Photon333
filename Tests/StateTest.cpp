// Project recall: everything the user set must come back in a fresh instance, whatever the
// host does with program numbers, and sessions from older versions must sound the same.
// Also checks full-length back-to-back notes, the case where Release used to do nothing.
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Parameters.h"
#include <cstdio>
#include <cmath>

static bool check (bool ok, const char* what)
{
    std::printf ("%s state: %s\n", ok ? "ok  " : "FAIL", what);
    return ok;
}

static float get (PhotonProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }

static void set (PhotonProcessor& p, const char* id, float plain)
{
    if (auto* rp = p.apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (plain));
}

static bool sameParams (PhotonProcessor& a, PhotonProcessor& b)
{
    bool ok = true;
    for (int i = 0; i < a.getParameters().size(); ++i)
    {
        auto* pa = dynamic_cast<juce::AudioProcessorParameterWithID*> (a.getParameters()[i]);
        const juce::String id = pa->getParameterID();
        if (id == pid::manAccent || id == pid::manSlide) continue;      // momentary: always restored released
        const float va = pa->getValue(), vb = b.getParameters()[i]->getValue();
        if (std::abs (va - vb) > 1.0e-3f)
        {
            std::printf ("FAIL state: %s saved %.5f restored %.5f\n", id.toRawUTF8(), va, vb);
            ok = false;
        }
    }
    return ok;
}

static juce::MemoryBlock editXml (const juce::MemoryBlock& in, const std::function<void (juce::XmlElement&)>& edit)
{
    auto xml = juce::AudioProcessor::getXmlFromBinary (in.getData(), (int) in.getSize());
    edit (*xml);
    juce::MemoryBlock out;
    juce::AudioProcessor::copyXmlToBinary (*xml, out);
    return out;
}

static void removeParam (juce::XmlElement& xml, const char* id)
{
    for (auto* e = xml.getFirstChildElement(); e != nullptr;)
    {
        auto* next = e->getNextElement();
        if (e->getStringAttribute ("id") == id) xml.removeChildElement (e, true);
        e = next;
    }
}

static const char* const newIn013[] = {
    pid::ampAttack, pid::ampSustain, pid::fenvSustain, pid::envCurve, pid::oscRetrig, pid::fxBypass,
    pid::distOn, pid::distType, pid::distDrive, pid::distTone, pid::distMix, pid::distTrim,
    pid::chorusOn, pid::chorusStyle, pid::chorusRate, pid::chorusDepth, pid::chorusMix,
    pid::phaserOn, pid::phaserRate, pid::phaserDepth, pid::phaserFb, pid::phaserMix };

static const char* const newIn014[] = { pid::stereoSpread, pid::fxTrim };

/** Four full-length notes, one per beat at 124 BPM, each "on" sent before the previous "off". */
static bool backToBackNotes()
{
    constexpr double sr = 48000.0;
    constexpr int block = 480;                                        // 10 ms
    auto render = [&] (float sustain, std::array<float, 4>& attack, std::array<float, 4>& tail)
    {
        PhotonProcessor p;
        p.loadPreset (0);
        set (p, pid::seqRun, 0.f); set (p, pid::oscDrift, 0.f);
        set (p, pid::ampShape, 1.f); set (p, pid::ampSustain, sustain); set (p, pid::mainDecay, 60.f);
        p.setPlayConfigDetails (0, 2, sr, block);
        p.prepareToPlay (sr, block);
        juce::AudioBuffer<float> buf (2, block);
        for (int b = 0; b < 48 * 4; ++b)
        {
            juce::MidiBuffer midi;
            const int beat = b / 48, in = b % 48;
            if (in == 0)
            {
                midi.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 80), 0);
                if (beat > 0) midi.addEvent (juce::MidiMessage::noteOff (1, 36), 0);
            }
            p.processBlock (buf, midi);
            const float level = buf.getRMSLevel (0, 0, block);
            if (in < 4)   attack[(size_t) beat] = std::max (attack[(size_t) beat], level);
            if (in == 40) tail[(size_t) beat] = level;
        }
    };
    std::array<float, 4> a0 {}, t0 {}, a1 {}, t1 {};
    render (0.f, a0, t0);
    render (1.f, a1, t1);
    auto db = [] (float x) { return 20.f * std::log10 (std::max (x, 1.0e-7f)); };
    float lo = 1e9f, hi = -1e9f;
    for (float x : a0) { lo = std::min (lo, db (x)); hi = std::max (hi, db (x)); }
    std::printf ("%s state: full-length notes: hits within %.2f dB, tail %.1f dB (sustain 0) vs %.1f dB (sustain 1)\n",
                 hi - lo < 1.f && db (t0[2]) < db (t1[2]) - 30.f ? "ok  " : "FAIL", hi - lo, db (t0[2]), db (t1[2]));
    return hi - lo < 1.f && db (t0[2]) < db (t1[2]) - 30.f;
}

/** Draws the editor without a window and prints it as a JPEG, so the layout can be checked from a CI log. */
static void printSnapshot (const char* name, bool basic, int skin)
{
    PhotonProcessor p;
    if (! basic) { p.loadPreset (23); p.setMonitorTarget (skin == 0 ? 1 : 0); }
    p.setSkin (skin); p.setBasicMode (basic); p.setEditorScale (1.f);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
    const auto image = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.f);
    juce::MemoryOutputStream out;
    juce::JPEGImageFormat jpeg;
    jpeg.setQuality (0.6f);
    jpeg.writeImageToStream (image, out);
    std::printf ("IMG:%s:%s:END\n", name, juce::Base64::toBase64 (out.getData(), out.getDataSize()).toRawUTF8());
}

bool runStateTests()
{
    bool ok = true;
    std::printf ("\nProject recall\n");

    PhotonProcessor a;
    a.loadPreset (7);
    juce::Random rng (333);
    for (auto* p : a.getParameters())
    {
        const float v = rng.nextFloat();
        p->setValueNotifyingHost (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr ? std::round (v) : v);   // a switch is on or off
    }
    set (a, pid::fltCutoff, 777.f);
    a.selectAB (1);
    set (a, pid::fltCutoff, 1234.f);
    Photon::Step st; st.note = 5; st.octave = 1; st.accent = true; st.slide = true;
    a.bank.set (3, 17, st);
    a.bank.names[3] = "Test Pattern";
    a.setSkin (1); a.setBasicMode (true); a.setMonitorOn (false); a.setMonitorTarget (1); a.setGridPage (2); a.setEditorScale (1.1f);
    a.browserState = { "777 Patterns", "", "777 Patterns/x" };

    juce::MemoryBlock saved;
    a.getStateInformation (saved);

    PhotonProcessor b;
    b.setStateInformation (saved.getData(), (int) saved.getSize());
    ok &= check (sameParams (a, b), "every parameter restored in a new instance");
    ok &= check (a.bank.snapshot() == b.bank.snapshot() && b.bank.names[3] == "Test Pattern", "all patterns and slot names");
    ok &= check (b.getSkin() == 1 && b.isBasicMode() && ! b.isMonitorOn() && b.getMonitorTarget() == 1 && b.getGridPage() == 2
                 && std::abs (b.getEditorScale() - 1.1f) < 0.001f && b.browserState.category == "777 Patterns", "UI mode, skin, size, page, browser");
    ok &= check (b.currentPreset() == 7, "preset name");

    b.setCurrentProgram (0); b.setCurrentProgram (3);
    b.prepareToPlay (48000.0, 256);
    ok &= check (sameParams (a, b), "a program change from the host cannot replace the patch");

    b.selectAB (0);
    ok &= check (std::abs (get (b, pid::fltCutoff) - 777.f) < 2.f, "A/B slots");

    // a session saved by v0.1.2: Blip + Envelope, preset 4 of the old list
    PhotonProcessor old;
    old.loadPreset (0);
    set (old, pid::envMode, 1.f); set (old, pid::ampShape, 0.f); set (old, pid::fltCutoff, 432.f);
    juce::MemoryBlock raw;
    old.getStateInformation (raw);
    // a session saved by v0.1.3: everything but the stereo controls and the monitor target
    const auto v013 = editXml (raw, [] (juce::XmlElement& x)
    {
        for (auto* id : newIn014) removeParam (x, id);
        x.setAttribute ("version", "0.1.3"); x.setAttribute ("program", 4); x.removeAttribute ("monitorTarget");
    });
    {
        PhotonProcessor d;
        for (auto* p : d.getParameters()) p->setValueNotifyingHost (0.9f);
        d.setMonitorTarget (1);
        d.setStateInformation (v013.getData(), (int) v013.getSize());
        ok &= check (get (d, pid::stereoSpread) < 0.001f && std::abs (get (d, pid::fxTrim)) < 0.05f && d.getMonitorTarget() == 0
                     && std::abs (get (d, pid::fltCutoff) - 432.f) < 1.f && d.currentPreset() == 4, "v0.1.3 session: same patch, mono voice");
    }

    const auto v012 = editXml (raw, [] (juce::XmlElement& x)
    {
        for (auto* id : newIn013) removeParam (x, id);
        x.setAttribute ("version", "0.1.2"); x.setAttribute ("program", 4);
        for (auto* n : { "basicMode", "monitorOn", "gridPage", "browserCategory", "browserTag", "browserKey" }) x.removeAttribute (n);
    });
    PhotonProcessor c;                                                 // dirty instance: nothing may leak through
    for (auto* p : c.getParameters()) p->setValueNotifyingHost (0.9f);
    c.setStateInformation (v012.getData(), (int) v012.getSize());
    ok &= check (std::abs (get (c, pid::fltCutoff) - 432.f) < 1.f && get (c, pid::ampSustain) < 0.001f
                 && get (c, pid::distOn) < 0.5f && get (c, pid::fxBypass) < 0.5f && std::abs (get (c, pid::ampAttack) - 1.f) < 0.01f
                 && c.currentPreset() == 6 && ! c.isBasicMode(), "v0.1.2 session: same sound, effects off");

    // a session saved by v0.1.1: no envelope mode either
    const auto v011 = editXml (v012, [] (juce::XmlElement& x) { removeParam (x, pid::envMode); x.setAttribute ("version", "0.1.1"); });
    c.setStateInformation (v011.getData(), (int) v011.getSize());
    ok &= check (get (c, pid::envMode) > 0.5f && get (c, pid::ampSustain) < 0.001f, "v0.1.1 session: Blip envelope");

    ok &= backToBackNotes();
    printSnapshot ("full", false, 0);
    printSnapshot ("hardware", false, 4);
    printSnapshot ("basic", true, 4);
    return ok;
}