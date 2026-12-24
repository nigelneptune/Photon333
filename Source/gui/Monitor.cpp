#include "Monitor.h"
#include "PluginProcessor.h"
#include "Parameters.h"

namespace Photon
{
WaveMonitor::WaveMonitor (PhotonProcessor& p) : proc (p)
{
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
    const bool filter = editingFilter();
    setTooltip (juce::String (filter ? "FILTER envelope: drag the point for Decay and Sustain."
                                     : "AMP envelope: drag the points for Attack, Decay + Sustain, and Release.")
                + " SUS is Sustain, the level a held note settles at (" + (filter ? "Flt Sustain" : "Amp Sustain")
                + " knob). Right-click: choose Amp or Filter. Wheel: Curve. Double-click: reset Curve.");
    lastEnv = -1; wasQuiet = false;
    repaint();
}

float WaveMonitor::value (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }

juce::Rectangle<float> WaveMonitor::wavePane() const
{
    auto r = getLocalBounds().toFloat().reduced (3.f);
    return r.removeFromLeft (r.getWidth() * 0.38f);
}

juce::Rectangle<float> WaveMonitor::envPane() const
{
    auto r = getLocalBounds().toFloat().reduced (3.f);
    r.removeFromLeft (r.getWidth() * 0.38f + 3.f);
    return r;
}

void WaveMonitor::resized() { power.setBounds (5, 4, 42, 28); }

juce::int64 WaveMonitor::envSignature() const
{
    juce::int64 h = 7 + proc.getMonitorTarget();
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

// ------------------------------------------------------------------------- envelope model
bool WaveMonitor::editingFilter() const { return proc.getMonitorTarget() == 1; }

void WaveMonitor::setTarget (bool filter)
{
    proc.setMonitorTarget (filter ? 1 : 0);
    updateRunning();
}

float WaveMonitor::Shape::at (float t) const
{
    auto held = [this] (float ms)
    {
        if (ms < attack) return 1.02f * (1.f - std::exp (-3.93f * ms / attack));
        const float d = ms - attack, e = std::exp (-6.9078f * d / decay);
        const float v = sustain + (1.f - sustain) * e * (1.f + curve * (1.f - e));
        return sags ? v * std::exp (-6.9078f * d / 3600.f) : v;
    };
    return juce::jlimit (0.f, 1.f, t < gate ? held (t) : held (gate) * std::exp (-6.9078f * (t - gate) / release));
}

WaveMonitor::Shape WaveMonitor::shape (bool filter) const
{
    const float ampDecay = value (pid::accDecay) + value (pid::mainDecay), fltDecay = value (pid::fenvDecay);
    Shape e;
    e.decay   = filter ? fltDecay : ampDecay;
    e.sustain = value (filter ? pid::fenvSustain : pid::ampSustain);
    e.attack  = filter ? 1.f : value (pid::ampAttack);
    e.release = filter ? fltDecay : juce::jmax (14.f, value (pid::ampRelease));
    e.curve   = value (pid::envCurve);
    e.sags    = ! filter && value (pid::envMode) < 0.5f && value (pid::ampShape) < 0.5f;
    e.gate    = value (pid::ampAttack) + 0.75f * juce::jmax (ampDecay, fltDecay) + 40.f;     // note length shown
    e.total   = e.gate * 1.35f + 0.3f * juce::jmin (value (pid::ampRelease), e.gate);
    if (dragging) { e.gate = heldGate; e.total = heldTotal; }
    return e;
}

juce::Rectangle<float> WaveMonitor::header() const    { return envPane().reduced (5.f, 3.f).removeFromTop (13.f); }
juce::Rectangle<float> WaveMonitor::curveArea() const { return envPane().reduced (6.f, 5.f).withTrimmedTop (16.f); }
juce::Rectangle<float> WaveMonitor::tab (bool filter) const
{
    auto h = header();
    const auto amp = h.removeFromLeft (27.f);
    return filter ? h.removeFromLeft (39.f) : amp;
}

juce::Path WaveMonitor::envelopePath (juce::Rectangle<float> r, const Shape& e) const
{
    juce::Path p;
    for (int i = 0; i <= 90; ++i)
    {
        const float k = (float) i / 90.f;
        const juce::Point<float> pt (r.getX() + r.getWidth() * k, r.getBottom() - r.getHeight() * e.at (e.total * k));
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    return p;
}

juce::Point<float> WaveMonitor::nodePosition (juce::Rectangle<float> r, const Shape& e, Node n) const
{
    const float ms = n == Node::Attack ? e.attack
                   : n == Node::Decay  ? e.attack + 0.5f * e.decay
                                       : juce::jmin (e.gate + 0.35f * e.release, e.total * 0.98f);
    return { r.getX() + r.getWidth() * juce::jlimit (0.f, 1.f, ms / e.total), r.getBottom() - r.getHeight() * e.at (ms) };
}

WaveMonitor::Node WaveMonitor::nodeAt (juce::Point<float> pos, bool filter) const
{
    const auto r = curveArea();
    const auto e = shape (filter);
    Node best = Node::None;
    float nearest = 11.f;
    for (auto n : { Node::Attack, Node::Decay, Node::Release })
    {
        if (filter && n != Node::Decay) continue;           // the filter has no separate attack or release
        const float d = nodePosition (r, e, n).getDistanceFrom (pos);
        if (d < nearest) { nearest = d; best = n; }
    }
    return best;
}

void WaveMonitor::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    auto r = getLocalBounds().toFloat();
    g.setColour (s.oledFrame); g.fillRoundedRectangle (r, 3.f);
    g.setColour (s.oledBg);
    g.fillRoundedRectangle (wavePane(), 1.5f);
    g.fillRoundedRectangle (envPane(), 1.5f);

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
    const bool filter = editingFilter();
    auto colourOf = [&s] (bool f) { return f ? s.gridSlide : s.oledText; };
    g.setFont (panelFont (9.5f));
    for (bool f : { false, true })
    {
        const auto t = tab (f);
        g.setColour (colourOf (f).withAlpha (f == filter ? 1.f : 0.5f));
        g.drawText (f ? "FILTER" : "AMP", t, juce::Justification::centredLeft, false);
        if (f == filter) g.fillRect (t.withTrimmedRight (5.f).removeFromBottom (1.f));
    }
    g.setColour (colourOf (filter));
    g.drawText ("SUS " + juce::String (juce::roundToInt (value (filter ? pid::fenvSustain : pid::ampSustain) * 100.f)) + "%",
                header(), juce::Justification::centredRight, false);

    const auto e = curveArea();
    g.setColour (colourOf (! filter).withAlpha (0.45f));
    g.strokePath (envelopePath (e, shape (! filter)), juce::PathStrokeType (1.2f));
    const auto active = shape (filter);
    g.setColour (colourOf (filter));
    g.strokePath (envelopePath (e, active), juce::PathStrokeType (1.8f));
    for (auto n : { Node::Attack, Node::Decay, Node::Release })
    {
        if (filter && n != Node::Decay) continue;
        const auto box = juce::Rectangle<float> (7.f, 7.f).withCentre (nodePosition (e, active, n));
        g.setColour (dragging && n == dragNode ? colourOf (filter) : s.oledBg);
        g.fillRect (box);
        g.setColour (colourOf (filter));
        g.drawRect (box, 1.3f);
    }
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

void WaveMonitor::showMenu()
{
    const bool filter = editingFilter(), on = proc.isMonitorOn();
    juce::PopupMenu m;
    m.addSectionHeader ("Envelope to edit");
    m.addItem ("Amp",    on, ! filter, [this] { setTarget (false); });
    m.addItem ("Filter", on, filter,   [this] { setTarget (true); });
    m.addSeparator();
    m.addItem ("Reset Curve", on, false, [this] { setParam (pid::envCurve, 0.f, true); });
    m.addItem ("Monitor Power", true, on, [this, on] { proc.setMonitorOn (! on); updateRunning(); });
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition().withDeletionCheck (*this));
}

void WaveMonitor::mouseMove (const juce::MouseEvent& e)
{
    const bool grab = proc.isMonitorOn() && envPane().contains (e.position) && nodeAt (e.position, editingFilter()) != Node::None;
    setMouseCursor (grab ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void WaveMonitor::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showMenu(); return; }
    if (! proc.isMonitorOn() || ! envPane().contains (e.position)) return;
    for (bool f : { false, true })
        if (tab (f).expanded (2.f).contains (e.position)) { setTarget (f); return; }

    dragNode = nodeAt (e.position, editingFilter());
    if (dragNode == Node::None && nodeAt (e.position, ! editingFilter()) != Node::None)
    {
        setTarget (! editingFilter());                       // grabbed a point of the curve behind
        dragNode = nodeAt (e.position, editingFilter());
    }
    if (dragNode == Node::None) dragNode = Node::Decay;       // anywhere else moves the whole curve

    const bool filter = editingFilter();
    const auto now = shape (filter);
    heldGate = now.gate; heldTotal = now.total;
    msPerPixel = now.total / juce::jmax (20.f, curveArea().getWidth());
    switch (dragNode)
    {
        case Node::Attack:  gesture = { pid::ampAttack };  startA = value (pid::ampAttack); break;
        case Node::Release: gesture = { pid::ampRelease }; startA = value (pid::ampRelease); break;
        default:
            if (filter) gesture = { pid::fenvDecay, pid::fenvSustain };
            else        gesture = { pid::mainDecay, pid::ampSustain };
            startA = value (gesture[0]); startB = value (gesture[1]);
            break;
    }
    dragging = true;
    for (auto* id : gesture) proc.apvts.getParameter (id)->beginChangeGesture();
    repaint();
}

void WaveMonitor::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const auto d = e.getOffsetFromDragStart().toFloat();
    if (dragNode == Node::Decay)
    {
        setParam (gesture[0], startA + d.x * msPerPixel / 0.5f, false);                     // the point sits half-way down the decay
        setParam (gesture[1], startB - d.y / juce::jmax (20.f, curveArea().getHeight()), false);
        if (onTouch) onTouch (std::abs (d.x) > std::abs (d.y) ? gesture[0] : gesture[1]);
    }
    else
    {
        setParam (gesture[0], startA * std::exp2 (d.x / 22.f), false);                      // times spanning 0.3 ms to 3 s
        if (onTouch) onTouch (gesture[0]);
    }
    repaint();
}

void WaveMonitor::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false; dragNode = Node::None;
    for (auto* id : gesture) proc.apvts.getParameter (id)->endChangeGesture();
    gesture.clear();
    repaint();
}

void WaveMonitor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! proc.isMonitorOn() || ! curveArea().contains (e.position)) return;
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
