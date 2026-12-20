#include "Widgets.h"
#include "PluginProcessor.h"
#include "Parameters.h"

namespace Photon
{
static const Skin& skinOf (juce::Component& c)
{
    if (auto* lf = dynamic_cast<SkinLookAndFeel*> (&c.getLookAndFeel())) return lf->skin();
    return getSkin (0);
}

static juce::Font monoFont (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

// ============================================================================ Knob
Knob::Knob (APVTS& s, const juce::String& id, const juce::String& text, TouchFn onTouch)
    : legend (text)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (225.f), juce::degreesToRadians (495.f), true);
    slider.setDoubleClickReturnValue (true, (double) s.getParameter (id)->convertFrom0to1 (s.getParameter (id)->getDefaultValue()));
    slider.onDragStart = [onTouch, id] { if (onTouch) onTouch (id); };
    slider.onValueChange = [this, onTouch, id] { if (onTouch && slider.isMouseButtonDown()) onTouch (id); };
    addAndMakeVisible (slider);
    att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedBottom (16));
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (skinOf (*this).legend);
    g.setFont (panelFont (10.5f));
    g.drawFittedText (legend.toUpperCase(), getLocalBounds().removeFromBottom (16), juce::Justification::centred, 1, 0.8f);
}

// ===================================================================== ChoiceSwitch
ChoiceSwitch::ChoiceSwitch (APVTS& s, const juce::String& id, const juce::String& text,
                            juce::StringArray opts, TouchFn onTouch)
    : param (*s.getParameter (id)),
      att (param, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr),
      legend (text), labels (std::move (opts)), touch (std::move (onTouch))
{
    att.sendInitialUpdate();
}

void ChoiceSwitch::mouseDown (const juce::MouseEvent&)
{
    const int n = juce::jmax (2, labels.size());
    att.setValueAsCompleteGesture ((float) ((index + 1) % n));
    if (touch) touch (param.getParameterID());
}

void ChoiceSwitch::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    auto r = getLocalBounds().toFloat();
    auto legendArea = r.removeFromBottom (16.f);
    const int n = juce::jmax (2, labels.size());

    g.setFont (panelFont (9.5f));
    g.setColour (s.legendDim);
    g.drawFittedText (labels[0].toUpperCase(), r.removeFromTop (13.f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
    g.drawFittedText (labels[n - 1].toUpperCase(), r.removeFromBottom (13.f).toNearestInt(), juce::Justification::centred, 1, 0.7f);

    // switch body
    const float d = juce::jmin (r.getWidth(), r.getHeight()) * 0.8f;
    auto plate = r.withSizeKeepingCentre (d, d);
    g.setColour (s.knobBody); g.fillEllipse (plate);
    g.setColour (s.knobRim);  g.drawEllipse (plate, 1.5f);

    // lever: up (0), centre (1 of 3), down (last)
    const float t = (float) index / (float) (n - 1);
    const auto c = plate.getCentre();
    const auto tip = juce::Point<float> (c.x, plate.getY() - d * 0.15f + t * (d * 1.3f));
    g.setColour (s.knobPointer.withAlpha (0.9f));
    g.drawLine ({ c, tip }, d * 0.22f);
    g.fillEllipse (juce::Rectangle<float> (d * 0.34f, d * 0.34f).withCentre (tip));

    if (n == 3 && index == 1)
    {
        g.setColour (s.legendDim);
        g.setFont (panelFont (8.5f, false));
        g.drawText (labels[1].toUpperCase(), plate.translated (d * 0.75f, 0.f).toNearestInt(), juce::Justification::centredLeft);
    }

    g.setColour (s.legend);
    g.setFont (panelFont (10.5f));
    g.drawFittedText (legend.toUpperCase(), legendArea.toNearestInt(), juce::Justification::centred, 1, 0.8f);
}

// ======================================================================= LedButton
LedButton::LedButton (APVTS& s, const juce::String& id, const juce::String& text, TouchFn onTouch)
    : juce::TextButton (text)
{
    setClickingTogglesState (true);
    onClick = [onTouch, id] { if (onTouch) onTouch (id); };
    att = std::make_unique<APVTS::ButtonAttachment> (s, id, *this);
}

// ===================================================================== OledDisplay
OledDisplay::OledDisplay (PhotonProcessor& p) : proc (p) { startTimerHz (30); }

void OledDisplay::showParam (const juce::String& id)
{
    touchedId = id;
    touchedAt = juce::Time::getMillisecondCounterHiRes();
    repaint();
}

void OledDisplay::timerCallback()
{
    // repaint only when something visible can have changed
    const int step = proc.getPlayingStep();
    if (step != lastStep || touchedId.isNotEmpty() || proc.isSeqRunning())
    {
        lastStep = step;
        repaint();
    }
}

void OledDisplay::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    auto r = getLocalBounds().toFloat();

    g.setColour (s.oledFrame); g.fillRoundedRectangle (r, 6.f);
    auto screen = r.reduced (5.f);
    g.setColour (s.oledBg); g.fillRoundedRectangle (screen, 3.f);

    // scanline texture for that OLED pixel feel
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    for (float y = screen.getY(); y < screen.getBottom(); y += 2.f)
        g.drawHorizontalLine ((int) y, screen.getX(), screen.getRight());

    auto area = screen.reduced (10.f, 6.f);
    auto& st = proc.apvts;
    auto val = [&st] (const char* id) { return st.getRawParameterValue (id)->load(); };

    const int  len     = (int) val (pid::seqLength);
    const int  pattern = (int) val (pid::seqPattern);
    const int  step    = proc.getPlayingStep();
    const bool running = proc.isSeqRunning();

    // line 1: pattern / step / transport
    g.setColour (s.oledText);
    g.setFont (monoFont (13.f, true));
    auto line = area.removeFromTop (17.f);
    g.drawText (juce::String::formatted ("PATTERN %02d   STEP %02d/%02d", pattern, juce::jmax (0, step) + 1, len),
                line, juce::Justification::centredLeft);
    g.drawText (running ? "> PLAY" : "# STOP", line, juce::Justification::centredRight);

    // centre: touched parameter in large type
    const bool fresh = touchedId.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() - touchedAt < 2500.0;
    auto mid = area.removeFromTop (area.getHeight() - 34.f);
    if (fresh)
    {
        if (auto* p = st.getParameter (touchedId))
        {
            g.setFont (monoFont (12.f));
            g.setColour (s.oledText.withAlpha (0.7f));
            g.drawText (p->getName (32).toUpperCase(), mid.removeFromTop (16.f), juce::Justification::centredLeft);
            g.setColour (s.oledText);
            g.setFont (monoFont (juce::jmin (30.f, mid.getHeight() * 0.9f), true));
            g.drawText (formatParamForDisplay (*p), mid, juce::Justification::centredLeft);
        }
    }
    else
    {
        g.setFont (monoFont (juce::jmin (24.f, mid.getHeight() * 0.7f), true));
        g.setColour (s.oledText);
        g.drawText ("PHOTON 333", mid.removeFromTop (mid.getHeight() * 0.6f), juce::Justification::centredLeft);
        g.setFont (monoFont (12.f));
        g.setColour (s.oledText.withAlpha (0.7f));
        g.drawText (proc.getProgramName (proc.getCurrentProgram()).toUpperCase(), mid, juce::Justification::centredLeft);
    }

    // line 3: tempo / rate / swing / slope / live cutoff
    static const char* rates[] = { "1/8", "1/16", "1/16T", "1/32" };
    g.setFont (monoFont (12.f));
    g.setColour (s.oledText);
    const float fc = proc.getLiveCutoff();
    // (String::formatted's %s is wide-char on Windows, so build this line by concatenation)
    juce::String info;
    info << juce::String (proc.getHostBpm(), 1) << " BPM  "
         << rates[juce::jlimit (0, 3, (int) val (pid::seqRate))]
         << "  SW " << (int) val (pid::seqSwing) << "%  "
         << (val (pid::fltSlope) > 0.5f ? "7P" : "3P")
         << "  FC " << (fc >= 1000.f ? juce::String (fc / 1000.f, 1) + "k" : juce::String ((int) fc))
         << (val (pid::remixOn) > 0.5f ? "  REMIX" : "");
    g.drawText (info, area.removeFromTop (16.f), juce::Justification::centredLeft);

    // step bar
    auto bar = area.removeFromBottom (12.f);
    const float w = bar.getWidth() / (float) juce::jmax (1, len);
    for (int i = 0; i < len; ++i)
    {
        auto c = juce::Rectangle<float> (bar.getX() + i * w, bar.getY(), juce::jmax (1.f, w - 1.f), bar.getHeight());
        g.setColour (i == step && running ? s.oledText : s.oledDim);
        g.fillRect (i % 4 == 0 ? c : c.reduced (0.f, 2.f));
    }
}

// ======================================================================== StepGrid
static constexpr float laneWeight[] = { 1.0f, 2.2f, 1.0f, 0.9f, 0.9f, 1.1f, 0.9f };
static const char* laneName[] = { "GATE", "NOTE", "OCT", "ACCENT", "SLIDE", "PROB", "RATCHET" };
static const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

StepGrid::StepGrid (PhotonProcessor& p) : proc (p) { startTimerHz (20); }

int StepGrid::patternIndex() const
{
    return juce::jlimit (0, kNumPatterns - 1, (int) proc.apvts.getRawParameterValue (pid::seqPattern)->load() - 1);
}

void StepGrid::timerCallback()
{
    // Pattern data can change from presets, state recall or host automation of
    // pattern/length, so the grid simply redraws at the timer rate (cheap vectors).
    lastPlaying = proc.getPlayingStep();
    repaint();
}

juce::Rectangle<float> StepGrid::cell (int lane, int col) const
{
    float total = 0.f; for (auto w : laneWeight) total += w;
    const float h = (float) getHeight();
    float y = 0.f;
    for (int l = 0; l < lane; ++l) y += laneWeight[l] / total * h;
    const float lh = laneWeight[lane] / total * h;
    const float cw = ((float) getWidth() - labelW) / 16.f;
    return { labelW + col * cw, y, cw, lh };
}

bool StepGrid::hit (juce::Point<float> p, int& lane, int& col) const
{
    for (int l = 0; l < NumLanes; ++l)
        for (int c = 0; c < 16; ++c)
            if (cell (l, c).contains (p)) { lane = l; col = c; return true; }
    return false;
}

void StepGrid::paint (juce::Graphics& g)
{
    const auto& sk = skinOf (*this);
    g.setColour (sk.gridBg);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.f);

    const int pat = patternIndex();
    const int len = (int) proc.apvts.getRawParameterValue (pid::seqLength)->load();
    const int playing = proc.getPlayingStep();

    for (int l = 0; l < NumLanes; ++l)
    {
        auto lr = cell (l, 0).withX (0.f).withWidth (labelW - 4.f);
        g.setColour (sk.legendDim);
        g.setFont (panelFont (9.5f));
        g.drawText (laneName[l], lr.reduced (4.f, 0.f), juce::Justification::centredLeft);
    }

    for (int c = 0; c < 16; ++c)
    {
        const int idx = page * 16 + c;
        const Step st = proc.bank.get (pat, idx);
        const bool inLoop = idx < len;
        const float alpha = inLoop ? 1.f : 0.3f;

        if (idx == playing && proc.isSeqRunning())
        {
            g.setColour (sk.gridPlayhead);
            g.fillRect (cell (0, c).getUnion (cell (NumLanes - 1, c)));
        }

        for (int l = 0; l < NumLanes; ++l)
        {
            auto r = cell (l, c).reduced (2.f);
            g.setColour (sk.gridLine.withAlpha (alpha));
            g.drawRoundedRectangle (r, 2.f, 1.f);
            g.setFont (monoFont (juce::jmin (12.f, r.getHeight() * 0.6f), true));

            switch (l)
            {
                case Gate:
                    g.setColour ((st.gate ? sk.gridOn : sk.gridLine).withAlpha (alpha));
                    if (st.gate) g.fillRoundedRectangle (r.reduced (3.f), 2.f);
                    break;
                case Note:
                {
                    const float frac = (float) st.note / 11.f;
                    auto bar = r.reduced (3.f);
                    bar = bar.withTrimmedTop (bar.getHeight() * (1.f - (0.15f + 0.85f * frac)));
                    g.setColour ((st.gate ? sk.gridOn : sk.gridLine).withAlpha (0.35f * alpha));
                    g.fillRect (bar);
                    g.setColour ((st.gate ? sk.gridOn : sk.legendDim).withAlpha (alpha));
                    g.drawText (noteNames[st.note], r, juce::Justification::centred);
                    break;
                }
                case Octave:
                    g.setColour (sk.gridOn.withAlpha (alpha));
                    g.drawText (st.octave == 0 ? juce::String ("0")
                                               : juce::String (st.octave > 0 ? "+" : "") + juce::String (st.octave),
                                r, juce::Justification::centred);
                    break;
                case Accent:
                    if (st.accent) { g.setColour (sk.gridAccent.withAlpha (alpha)); g.fillRoundedRectangle (r.reduced (3.f), 2.f); }
                    break;
                case Slide:
                    if (st.slide) { g.setColour (sk.gridSlide.withAlpha (alpha)); g.fillRoundedRectangle (r.reduced (3.f), 2.f); }
                    break;
                case Prob:
                {
                    auto bar = r.reduced (3.f);
                    g.setColour (sk.gridOn.withAlpha (0.45f * alpha));
                    g.fillRect (bar.withWidth (bar.getWidth() * (float) st.prob / 100.f));
                    if (st.prob < 100) { g.setColour (sk.gridOn.withAlpha (alpha)); g.drawText (juce::String (st.prob), r, juce::Justification::centred); }
                    break;
                }
                case Ratchet:
                    g.setColour ((st.ratchet > 1 ? sk.gridAccent : sk.gridLine).withAlpha (alpha));
                    g.drawText ("x" + juce::String (st.ratchet), r, juce::Justification::centred);
                    break;
                default: break;
            }
        }

        // step number
        g.setColour (sk.legendDim.withAlpha (alpha));
        g.setFont (panelFont (8.5f));
        g.drawText (juce::String (idx + 1), cell (0, c).withHeight (10.f).translated (0.f, -1.f), juce::Justification::centredTop);
    }
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    int lane, col;
    dragLane = -1;
    if (! hit (e.position, lane, col)) return;

    const int pat = patternIndex(), idx = page * 16 + col;
    Step st = proc.bank.get (pat, idx);

    switch (lane)
    {
        case Gate:    st.gate   = ! st.gate;   break;
        case Accent:  st.accent = ! st.accent; break;
        case Slide:   st.slide  = ! st.slide;  break;
        case Ratchet: st.ratchet = st.ratchet % 4 + 1; break;
        case Note:    dragStartValue = st.note;   break;
        case Octave:  dragStartValue = st.octave; break;
        case Prob:    dragStartValue = st.prob;   break;
        default: break;
    }
    if (e.mods.isPopupMenu() && lane == Note) { st.note = 0; st.octave = 0; }

    dragLane = lane; dragCol = col; dragStartY = e.position.y;
    proc.bank.set (pat, idx, st);
    proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    if (onInfo) onInfo (juce::String ("STEP ") + juce::String (idx + 1));
    repaint();
}

void StepGrid::mouseDrag (const juce::MouseEvent& e)
{
    if (dragLane != Note && dragLane != Octave && dragLane != Prob) return;
    const int pat = patternIndex(), idx = page * 16 + dragCol;
    Step st = proc.bank.get (pat, idx);
    const float dy = dragStartY - e.position.y;

    if (dragLane == Note)   st.note   = juce::jlimit (0, 11, dragStartValue + (int) (dy / 6.f));
    if (dragLane == Octave) st.octave = juce::jlimit (-2, 2, dragStartValue + (int) (dy / 18.f));
    if (dragLane == Prob)   st.prob   = juce::jlimit (0, 100, dragStartValue + (int) dy);

    proc.bank.set (pat, idx, st);
    repaint();
}
} // namespace Photon
