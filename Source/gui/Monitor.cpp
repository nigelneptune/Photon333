#include "Monitor.h"
#include "PluginProcessor.h"
#include "Parameters.h"

namespace Photon
{
WaveMonitor::WaveMonitor (PhotonProcessor& p) : proc (p)
{
    setTooltip ("Envelope: drag sideways = Main Decay, up/down = Amp Sustain, wheel = Curve, double-click = reset Curve");
    power.setTooltip ("Monitor power. Off stops its timer, drawing and audio capture.");
    power.setClickingTogglesState (true);
    power.onClick = [this] { proc.setMonitorOn (power.getToggleState()); updateRunning(); };
    addAndMakeVisible (power);
    updateRunning();
}

WaveMonitor::~WaveMonitor()
{
    stopTimer();
    proc.setScopeActive (false);
}

void WaveMonitor::setLive (bool panelVisible) { live = panelVisible; updateRunning(); }

void WaveMonitor::updateRunning()
{
    const bool on = proc.isMonitorOn();
    power.setToggleState (on, juce::dontSendNotification);
    proc.setScopeActive (on && live);
    if (on && live) startTimerHz (24); else stopTimer();
    lastEnv = -1; wasQuiet = false;
    repaint();
}

float WaveMonitor::value (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }

juce::Rectangle<float> WaveMonitor::wavePane() const
{
    auto r = getLocalBounds().toFloat().reduced (3.f);
    return r.removeFromLeft (r.getWidth() * 0.46f);
}

juce::Rectangle<float> WaveMonitor::envPane() const
{
    auto r = getLocalBounds().toFloat().reduced (3.f);
    r.removeFromLeft (r.getWidth() * 0.46f + 3.f);
    return r;
}

void WaveMonitor::resized() { power.setBounds (5, 4, 42, 28); }

juce::int64 WaveMonitor::envSignature() const
{
    juce::int64 h = 7;
    for (auto* id : { pid::envMode, pid::ampShape, pid::ampAttack, pid::accDecay, pid::mainDecay, pid::ampSustain, pid::ampRelease,
                      pid::envCurve, pid::fenvDecay, pid::fenvSustain })
        h = (juce::int64) ((juce::uint64) h * 31u + (juce::uint64) juce::roundToInt (value (id) * 1000.f));
    return h;
}

void WaveMonitor::timerCallback()
{
    // Take the newest stretch that starts on a rising zero crossing, so the picture stands still.
    const int end = proc.getScopeWritePos(), span = (int) wave.size() * 2;       // every 2nd sample
    int start = end - span;
    for (int back = 0; back < PhotonProcessor::kScopeSize - span - 2; ++back)
    {
        const int i = end - span - back;
        if (proc.getScopeSample (i - 1) < 0.f && proc.getScopeSample (i) >= 0.f) { start = i; break; }
    }
    float peak = 0.f;
    for (size_t k = 0; k < wave.size(); ++k)
    {
        wave[k] = proc.getScopeSample (start + (int) k * 2);
        peak = juce::jmax (peak, std::abs (wave[k]));
    }

    const bool quiet = peak < 1.0e-4f;
    const auto env = envSignature();
    if (! (quiet && wasQuiet) || env != lastEnv) repaint();                      // silence is drawn once
    wasQuiet = quiet; lastEnv = env;
}

juce::Path WaveMonitor::envelopePath (juce::Rectangle<float> r, bool filter) const
{
    const bool classic = value (pid::envMode) < 0.5f && value (pid::ampShape) < 0.5f;
    const float decay   = filter ? value (pid::fenvDecay) : value (pid::accDecay) + value (pid::mainDecay);
    const float ampLen  = juce::jmax (value (pid::accDecay) + value (pid::mainDecay), value (pid::fenvDecay));
    const float sustain = value (filter ? pid::fenvSustain : pid::ampSustain);
    const float attack  = filter ? 1.f : value (pid::ampAttack);
    const float release = filter ? decay : juce::jmax (14.f, value (pid::ampRelease));
    const float curve   = value (pid::envCurve);
    const float gate    = value (pid::ampAttack) + 0.75f * ampLen + 40.f;        // note length shown, ms
    const float total   = gate * 1.35f + 0.3f * juce::jmin (value (pid::ampRelease), gate);

    auto shaped = [curve] (float e) { return e * (1.f + curve * (1.f - e)); };
    auto held = [&] (float t)
    {
        if (t < attack) return 1.02f * (1.f - std::exp (-3.93f * t / attack));
        const float d = t - attack;
        float v = sustain + (1.f - sustain) * shaped (std::exp (-6.9078f * d / decay));
        if (classic && ! filter) v *= std::exp (-6.9078f * d / 3600.f);
        return v;
    };

    juce::Path p;
    const float atGate = held (gate);
    for (int i = 0; i <= 90; ++i)
    {
        const float t = total * (float) i / 90.f;
        const float v = t < gate ? held (t) : atGate * std::exp (-6.9078f * (t - gate) / release);
        const float x = r.getX() + r.getWidth() * (float) i / 90.f, y = r.getBottom() - r.getHeight() * juce::jlimit (0.f, 1.f, v);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    return p;
}

void WaveMonitor::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    auto r = getLocalBounds().toFloat();
    g.setColour (s.oledFrame); g.fillRoundedRectangle (r, 5.f);
    g.setColour (s.oledBg);
    g.fillRoundedRectangle (wavePane(), 3.f);
    g.fillRoundedRectangle (envPane(), 3.f);

    if (! proc.isMonitorOn())
    {
        g.setColour (s.oledDim);
        g.setFont (panelFont (11.f));
        g.drawText ("MONITOR OFF", envPane(), juce::Justification::centred);
        return;
    }

    // ---- waveform -----------------------------------------------------------------
    const auto w = wavePane().reduced (4.f, 6.f);
    g.setColour (s.oledDim);
    g.drawHorizontalLine ((int) w.getCentreY(), w.getX(), w.getRight());
    float peak = 0.05f;
    for (float v : wave) peak = juce::jmax (peak, std::abs (v));
    juce::Path p;
    for (size_t k = 0; k < wave.size(); k += 4)
    {
        const float x = w.getX() + w.getWidth() * (float) k / (float) wave.size();
        const float y = w.getCentreY() - 0.47f * w.getHeight() * wave[k] / peak;
        if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (s.oledText);
    g.strokePath (p, juce::PathStrokeType (1.3f));

    // ---- envelopes ------------------------------------------------------------------
    auto e = envPane().reduced (5.f, 4.f);
    auto text = e.removeFromTop (12.f);
    g.setFont (panelFont (9.5f, false));
    g.setColour (s.oledText.withAlpha (0.8f));
    g.drawText ("AMP", text, juce::Justification::centredLeft);
    g.setColour (s.gridSlide);
    g.drawText ("FILTER", text, juce::Justification::centred);
    g.setColour (s.oledText.withAlpha (0.8f));
    g.drawText ("S " + juce::String (juce::roundToInt (value (pid::ampSustain) * 100.f)) + "%", text, juce::Justification::centredRight);
    g.setColour (s.gridSlide.withAlpha (0.75f));
    g.strokePath (envelopePath (e, true), juce::PathStrokeType (1.2f));
    g.setColour (s.oledText);
    g.strokePath (envelopePath (e, false), juce::PathStrokeType (1.8f));
}

void WaveMonitor::setParam (const char* id, float real, bool completeGesture)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        if (completeGesture) p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (p->getNormalisableRange().start, p->getNormalisableRange().end, real)));
        if (completeGesture) p->endChangeGesture();
    }
}

void WaveMonitor::mouseDown (const juce::MouseEvent& e)
{
    if (! proc.isMonitorOn() || ! envPane().contains (e.position) || e.mods.isPopupMenu()) return;
    dragging = true;
    startDecay = value (pid::mainDecay); startSustain = value (pid::ampSustain);
    for (auto* id : { pid::mainDecay, pid::ampSustain }) proc.apvts.getParameter (id)->beginChangeGesture();
}

void WaveMonitor::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const auto d = e.getOffsetFromDragStart().toFloat();
    setParam (pid::mainDecay, startDecay * std::exp2 (d.x / 40.f), false);
    setParam (pid::ampSustain, startSustain - d.y / juce::jmax (20.f, envPane().getHeight()), false);
    if (onTouch) onTouch (std::abs (d.x) > std::abs (d.y) ? pid::mainDecay : pid::ampSustain);
}

void WaveMonitor::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    for (auto* id : { pid::mainDecay, pid::ampSustain }) proc.apvts.getParameter (id)->endChangeGesture();
}

void WaveMonitor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! proc.isMonitorOn() || ! envPane().contains (e.position)) return;
    setParam (pid::envCurve, 0.f, true);
    if (onTouch) onTouch (pid::envCurve);
}

void WaveMonitor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (! proc.isMonitorOn() || ! envPane().contains (e.position)) return;
    setParam (pid::envCurve, value (pid::envCurve) + (wheel.deltaY > 0.f ? 0.05f : -0.05f), true);
    if (onTouch) onTouch (pid::envCurve);
}
}
