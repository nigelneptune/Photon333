#include "Widgets.h"
#include "PluginProcessor.h"
#include "Parameters.h"
#include "seq/PatternTools.h"

namespace Photon
{
static juce::Font monoFont (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

juce::String tooltipFor (const juce::RangedAudioParameter& p)
{
    return p.getName (64) + ": " + formatParamForDisplay (p) + "   (right-click: MIDI learn)";
}

// ====================================================================== PanelSlider
void PanelSlider::mouseDown (const juce::MouseEvent& e)
{
    rightClicked = e.mods.isPopupMenu();
    if (rightClicked) { if (onRightClick) onRightClick(); return; }
    juce::Slider::mouseDown (e);
}
void PanelSlider::mouseDrag (const juce::MouseEvent& e) { if (! rightClicked) juce::Slider::mouseDrag (e); }
void PanelSlider::mouseUp (const juce::MouseEvent& e)   { if (! rightClicked) juce::Slider::mouseUp (e); rightClicked = false; }

// ============================================================================ Knob
Knob::Knob (APVTS& s, const juce::String& id, const juce::String& text, TouchFn onTouch, MenuFn onMenu)
    : slider (*s.getParameter (id)), readout (*s.getParameter (id)), legend (text)
{
    addAndMakeVisible (readout);
    readout.onCommitted = [onTouch, id] { if (onTouch) onTouch (id); };
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (225.f), juce::degreesToRadians (495.f), true);
    slider.setDoubleClickReturnValue (true, (double) s.getParameter (id)->convertFrom0to1 (s.getParameter (id)->getDefaultValue()));
    slider.setPopupDisplayEnabled (false, false, nullptr);
    slider.onDragStart = [onTouch, id] { if (onTouch) onTouch (id); };
    slider.onValueChange = [this, onTouch, id] { if (onTouch && slider.isMouseButtonDown()) onTouch (id); };
    slider.onRightClick = [onMenu, onTouch, id] { if (onTouch) onTouch (id); if (onMenu) onMenu (id); };
    addAndMakeVisible (slider);
    att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (15);                                   // legend
    readout.setBounds (r.removeFromBottom (15).reduced (juce::jmax (2, getWidth() / 10), 1));
    slider.setBounds (waveIcons ? r.reduced (13, 0) : r);     // icons live in the margins, clear of the knob
}

void Knob::lookAndFeelChanged()
{
    const auto& s = skinOf (*this);
    readout.textColour = s.oledText;
    readout.backColour = s.oledBg.withAlpha (0.75f);
    readout.editBack   = s.oledBg;
    readout.accent     = s.knobArc;
    readout.repaint();
}

// ================================================================= MomentaryButton
MomentaryButton::MomentaryButton (APVTS& s, const juce::String& id, const juce::String& text, TouchFn onTouch, MenuFn onMenu)
    : juce::TextButton (text), param (*s.getParameter (id)),
      att (param, [this] (float v) { setToggleState (v > 0.5f, juce::dontSendNotification); }, nullptr),
      touch (std::move (onTouch)), menu (std::move (onMenu))
{
    setClickingTogglesState (false);
    att.sendInitialUpdate();
}

void MomentaryButton::mouseDown (const juce::MouseEvent& e)
{
    if (touch) touch (param.getParameterID());
    if (e.mods.isPopupMenu()) { if (menu) menu (param.getParameterID()); return; }
    att.beginGesture();
    att.setValueAsPartOfGesture (1.f);
    juce::TextButton::mouseDown (e);
}

void MomentaryButton::mouseUp (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    att.setValueAsPartOfGesture (0.f);
    att.endGesture();
    juce::TextButton::mouseUp (e);
}

void Knob::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    if (readout.textColour != s.oledText) lookAndFeelChanged();   // skin may arrive late
    g.setFont (panelFont (10.5f));
    drawLegend (g, s, legend.toUpperCase(), getLocalBounds().removeFromBottom (15).toFloat(), juce::Justification::centred, s.legend);

    if (waveIcons)
    {
        const auto b = slider.getBounds().toFloat();
        const float y = b.getCentreY() + juce::jmin (b.getWidth(), b.getHeight()) * 0.30f;
        const float w = 11.f, h = 9.f;
        juce::Path saw, sq;
        const float xl = b.getX() - w - 1.f, xr = b.getRight() + 1.f;
        saw.startNewSubPath (xl, y + h); saw.lineTo (xl + w, y); saw.lineTo (xl + w, y + h);
        sq.startNewSubPath (xr, y + h); sq.lineTo (xr, y); sq.lineTo (xr + w * 0.5f, y); sq.lineTo (xr + w * 0.5f, y + h);
        sq.lineTo (xr + w, y + h); sq.lineTo (xr + w, y);
        g.setColour (s.legend);
        g.strokePath (saw, juce::PathStrokeType (1.6f));
        g.strokePath (sq, juce::PathStrokeType (1.6f));
    }
}

// ===================================================================== ChoiceSwitch
ChoiceSwitch::ChoiceSwitch (APVTS& s, const juce::String& id, const juce::String& text,
                            juce::StringArray opts, TouchFn onTouch, MenuFn onMenu)
    : param (*s.getParameter (id)),
      att (param, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr),
      legend (text), labels (std::move (opts)), touch (std::move (onTouch)), menu (std::move (onMenu))
{
    att.sendInitialUpdate();
}

void ChoiceSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (touch) touch (param.getParameterID());
    if (e.mods.isPopupMenu()) { if (menu) menu (param.getParameterID()); return; }
    const int n = juce::jmax (2, labels.size());
    int want = (index + 1) % n;
    if (! slot().expanded (3.f).contains (e.position))
        for (int i = 0; i < n; ++i)
            if (row (i).contains (e.position)) want = i;
    if (want == index) return;
    if (beforeUserChange) beforeUserChange();
    att.setValueAsCompleteGesture ((float) want);
    if (afterUserChange) afterUserChange();
}

juce::Rectangle<float> ChoiceSwitch::row (int option) const
{
    const int n = juce::jmax (2, labels.size());
    auto area = getLocalBounds().toFloat().withTrimmedBottom (18.f).reduced (0.f, 4.f);
    const float h = juce::jmin (24.f, area.getHeight() / (float) n);
    area = area.withSizeKeepingCentre (juce::jmin (area.getWidth(), 72.f), h * (float) n);
    return area.withHeight (h).translated (0.f, h * (float) option);
}

juce::Rectangle<float> ChoiceSwitch::slot() const
{
    const auto top = row (0), bottom = row (juce::jmax (2, labels.size()) - 1);
    return top.getUnion (bottom).withWidth (16.f).reduced (0.f, 1.f);
}

void ChoiceSwitch::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    const int n = juce::jmax (2, labels.size());
    const auto track = slot();

    g.setColour (s.buttonEdge);
    g.fillRoundedRectangle (track, 2.f);
    g.setColour (s.knobRim.withAlpha (0.7f));
    g.drawRoundedRectangle (track, 2.f, 1.f);

    for (int i = 0; i < n; ++i)
    {
        const auto r = row (i);
        const bool on = i == index;
        g.setColour (on ? s.legend : s.legendDim.withAlpha (0.75f));
        g.setFont (panelFont (on ? 10.5f : 10.f, on));
        g.drawFittedText (labels[i].toUpperCase(), r.withTrimmedLeft (track.getWidth() + 5.f).toNearestInt(),
                          juce::Justification::centredLeft, 1, 0.6f);
    }

    const auto cap = row (juce::jlimit (0, n - 1, index)).withWidth (track.getWidth()).reduced (2.f, 3.f);
    g.setGradientFill (juce::ColourGradient (s.knobCap.brighter (0.5f), cap.getX(), cap.getY(),
                                             s.knobCap.darker (0.2f), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 1.5f);
    g.setColour (s.knobArc);
    g.fillRect (cap.withSizeKeepingCentre (cap.getWidth() - 4.f, 2.f));

    g.setFont (panelFont (10.5f));
    drawLegend (g, s, legend.toUpperCase(), getLocalBounds().removeFromBottom (15).toFloat(), juce::Justification::centred, s.legend);
}

// ======================================================================= LedButton
LedButton::LedButton (APVTS& s, const juce::String& id, const juce::String& text, TouchFn onTouch, MenuFn onMenu)
    : juce::TextButton (text), param (*s.getParameter (id)), menu (std::move (onMenu))
{
    setClickingTogglesState (true);
    // Also called when a preset or project sets the button: only a real press counts as a touch.
    onClick = [this, onTouch, id] { if (pressed && onTouch) onTouch (id); };
    att = std::make_unique<APVTS::ButtonAttachment> (s, id, *this);
}

void LedButton::mouseDown (const juce::MouseEvent& e)
{
    rightClicked = e.mods.isPopupMenu();
    if (rightClicked) { if (menu) menu (param.getParameterID()); return; }
    pressed = true;
    juce::TextButton::mouseDown (e);
}

void LedButton::mouseUp (const juce::MouseEvent& e)
{
    if (rightClicked) { rightClicked = false; return; }
    juce::TextButton::mouseUp (e);
    pressed = false;
}

// ===================================================================== OledDisplay
OledDisplay::OledDisplay (PhotonProcessor& p) : proc (p) {}

/** Order-sensitive hash step for the "did anything visible change?" signatures. */
static juce::int64 mixSig (juce::int64 h, juce::int64 v) noexcept { return (juce::int64) (((juce::uint64) h ^ (juce::uint64) v) * 1099511628211ull); }

juce::int64 OledDisplay::signature() const
{
    auto val = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    const double now = juce::Time::getMillisecondCounterHiRes();
    const bool freshMsg = message.isNotEmpty() && now - messageAt < 3000.0;
    const bool fresh = touchedId.isNotEmpty() && now - touchedAt < 2500.0;
    juce::int64 h = 1469598103934665603LL;
    for (int v : { proc.getPlayingStep(), (int) proc.isSeqRunning(), proc.getPlayingPattern(), proc.getABSlot(), proc.currentPreset(),
                   (int) proc.isLearning(), (int) freshMsg, (int) fresh,
                   juce::roundToInt (12.f * std::log2 (juce::jmax (20.f, proc.getLiveCutoff()))),        // semitone steps are plenty
                   juce::roundToInt (proc.getHostBpm() * 10.f), juce::roundToInt (proc.getLimiterGrDb() * 2.f) })
        h = mixSig (h, v);
    for (auto* id : { pid::seqLength, pid::seqPattern, pid::seqRate, pid::seqSwing, pid::fltSlope, pid::remixOn, pid::stereoSpread })
        h = mixSig (h, juce::roundToInt (val (id) * 10.f));
    if (fresh)
        if (auto* p = proc.apvts.getParameter (touchedId)) h = mixSig (h, juce::roundToInt (p->getValue() * 100000.f));
    const int slot = juce::jlimit (0, kNumPatterns - 1, (int) val (pid::seqPattern) - 1);
    return mixSig (h, proc.bank.names[(size_t) slot].hashCode64());
}

void OledDisplay::showParam (const juce::String& id)
{
    touchedId = id;
    touchedAt = juce::Time::getMillisecondCounterHiRes();
    repaint();
}

void OledDisplay::showMessage (const juce::String& text)
{
    message = text;
    messageAt = juce::Time::getMillisecondCounterHiRes();
    repaint();
}

void OledDisplay::timerCallback()
{
    const auto sig = signature();
    if (sig != lastSignature) { lastSignature = sig; repaint(); }
}

void OledDisplay::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    auto r = getLocalBounds().toFloat();

    g.setColour (s.oledFrame); g.fillRoundedRectangle (r, 3.f);
    auto screen = r.reduced (5.f);
    g.setColour (s.oledBg); g.fillRoundedRectangle (screen, 1.5f);

    g.setColour (juce::Colours::black.withAlpha (0.18f));
    for (float y = screen.getY(); y < screen.getBottom(); y += 2.f)
        g.drawHorizontalLine ((int) y, screen.getX(), screen.getRight());

    auto area = screen.reduced (10.f, 6.f);
    auto& st = proc.apvts;
    auto val = [&st] (const char* id) { return st.getRawParameterValue (id)->load(); };

    const int  len     = (int) val (pid::seqLength);
    const int  pattern = proc.isSeqRunning() ? proc.getPlayingPattern() + 1 : (int) val (pid::seqPattern);
    const int  step    = proc.getPlayingStep();
    const bool running = proc.isSeqRunning();

    g.setColour (s.oledText);
    g.setFont (monoFont (13.f, true));
    auto line = area.removeFromTop (17.f);
    juce::String head;
    head << "PAT " << juce::String (pattern).paddedLeft ('0', 2) << "  STEP "
         << juce::String (juce::jmax (0, step) + 1).paddedLeft ('0', 2) << "/" << juce::String (len).paddedLeft ('0', 2)
         << "  [" << (proc.getABSlot() == 0 ? "A" : "B") << "]";
    g.drawText (head, line, juce::Justification::centredLeft);
    g.drawText (running ? "> PLAY" : "# STOP", line, juce::Justification::centredRight);

    const double now = juce::Time::getMillisecondCounterHiRes();
    const bool freshMsg = message.isNotEmpty() && now - messageAt < 3000.0;
    const bool fresh = touchedId.isNotEmpty() && now - touchedAt < 2500.0;
    auto mid = area.removeFromTop (area.getHeight() - 34.f);

    if (proc.isLearning())
    {
        g.setFont (monoFont (12.f));
        g.setColour (s.oledText.withAlpha (0.7f));
        g.drawText ("MIDI LEARN - MOVE A CONTROLLER", mid.removeFromTop (16.f), juce::Justification::centredLeft);
        g.setColour (s.oledText);
        g.setFont (monoFont (juce::jmin (22.f, mid.getHeight() * 0.8f), true));
        if (auto* p = st.getParameter (proc.learningParamId()))
            g.drawText (p->getName (32).toUpperCase(), mid, juce::Justification::centredLeft);
    }
    else if (freshMsg)
    {
        g.setColour (s.oledText);
        g.setFont (monoFont (13.f, true));
        g.drawFittedText (message.toUpperCase(), mid.toNearestInt(), juce::Justification::centredLeft, 3, 0.8f);
    }
    else if (fresh)
    {
        if (auto* p = st.getParameter (touchedId))
        {
            g.setFont (monoFont (12.f));
            g.setColour (s.oledText.withAlpha (0.7f));
            juce::String name = p->getName (32).toUpperCase();
            const int cc = proc.ccForParam (touchedId);
            if (cc >= 0) name << "   CC " << cc;
            g.drawText (name, mid.removeFromTop (16.f), juce::Justification::centredLeft);
            g.setColour (s.oledText);
            g.setFont (monoFont (juce::jmin (30.f, mid.getHeight() * 0.9f), true));
            g.drawText (formatParamForDisplay (*p), mid, juce::Justification::centredLeft);
        }
    }
    else
    {
        g.setFont (monoFont (juce::jmin (24.f, mid.getHeight() * 0.7f), true));
        g.setColour (s.oledText);
        // The product name is already on the faceplate: this screen shows what is loaded.
        const int prog = proc.currentPreset();
        g.drawFittedText (prog >= 0 ? proc.presetName (prog).toUpperCase() : juce::String ("INIT / USER"),
                          mid.removeFromTop (mid.getHeight() * 0.6f).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
        g.setFont (monoFont (12.f));
        g.setColour (s.oledText.withAlpha (0.7f));
        const auto& patName = proc.bank.names[(size_t) juce::jlimit (0, kNumPatterns - 1, pattern - 1)];
        const int spread = juce::roundToInt (val (pid::stereoSpread));
        juce::String sub = spread > 0 ? "STEREO " + juce::String (spread) + "%" : juce::String ("MONO VOICE");
        if (patName.isNotEmpty()) sub << "  |  " << patName.toUpperCase();
        g.drawFittedText (sub, mid.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    }

    static const char* rates[] = { "1/8", "1/16", "1/16T", "1/32" };
    g.setFont (monoFont (12.f));
    g.setColour (s.oledText);
    const float fc  = proc.hasRun() ? proc.getLiveCutoff() : val (pid::fltCutoff);
    const double bpm = proc.hasRun() ? (double) proc.getHostBpm() : (double) val (pid::seqTempo);
    const float gr = proc.getLimiterGrDb();
    // (String::formatted's %s is wide-char on Windows, so build this line by concatenation)
    juce::String info;
    info << juce::String (bpm, 1) << " BPM  "
         << rates[juce::jlimit (0, 3, (int) val (pid::seqRate))]
         << "  SW " << (int) val (pid::seqSwing) << "%  "
         << (val (pid::fltSlope) > 0.5f ? "7P" : "3P")
         << "  FC " << (fc >= 1000.f ? juce::String (fc / 1000.f, 1) + "k" : juce::String ((int) fc))
         << (val (pid::remixOn) > 0.5f ? "  REMIX" : "")
         << (gr < -0.5f ? "  LIM " + juce::String (gr, 1) : juce::String());
    g.drawText (info, area.removeFromTop (16.f), juce::Justification::centredLeft);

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
static constexpr float laneWeight[] = { 1.0f, 2.1f, 1.0f, 0.9f, 0.9f, 0.9f, 1.0f, 0.9f };
static constexpr float kNumberStrip = 11.f;                 // step numbers sit above the cells
static const char* laneName[] = { "GATE", "NOTE", "OCT", "ACCENT", "SLIDE", "TIE", "PROB", "RATCHET" };
static const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

StepGrid::StepGrid (PhotonProcessor& p) : proc (p) {}

juce::int64 StepGrid::signature() const
{
    const int pat = patternIndex();
    const int playing = proc.isSeqRunning() && proc.getPlayingPattern() == pat ? proc.getPlayingStep() : -1;
    juce::int64 h = mixSig (mixSig (pat + 1, page), (int) proc.apvts.getRawParameterValue (pid::seqLength)->load());
    h = mixSig (h, playing >= page * 16 && playing < page * 16 + 16 ? playing : -1);
    for (int i = page * 16; i < page * 16 + 16; ++i) h = mixSig (h, proc.bank.get (pat, i).pack());
    return h;
}

int StepGrid::patternIndex() const
{
    return juce::jlimit (0, kNumPatterns - 1, (int) proc.apvts.getRawParameterValue (pid::seqPattern)->load() - 1);
}

void StepGrid::timerCallback()
{
    const auto sig = signature();
    if (sig != lastSignature) { lastSignature = sig; repaint(); }
}

juce::Rectangle<float> StepGrid::cell (int lane, int col) const
{
    float total = 0.f; for (auto w : laneWeight) total += w;
    const float h = (float) getHeight() - kNumberStrip;
    float y = kNumberStrip;
    for (int l = 0; l < lane; ++l) y += laneWeight[l] / total * h;
    const float lh = laneWeight[lane] / total * h;
    const float cw = ((float) getWidth() - labelW) / 16.f;
    return { labelW + col * cw, y, cw, lh };
}

int StepGrid::colAt (float x) const
{
    const float cw = ((float) getWidth() - labelW) / 16.f;
    return juce::jlimit (0, 15, (int) std::floor ((x - labelW) / cw));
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
    const bool showPlayhead = proc.isSeqRunning() && proc.getPlayingPattern() == pat;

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
        const bool tied = st.gate && st.tie;

        if (idx == playing && showPlayhead)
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
                    if (tied)
                    {
                        // sustained: a bar bridging from the previous cell
                        g.setColour (sk.gridOn.withAlpha (0.5f * alpha));
                        g.fillRect (r.reduced (0.f, r.getHeight() * 0.32f).withX (r.getX() - 4.f).withWidth (r.getWidth() + 4.f));
                    }
                    else if (st.gate)
                    {
                        g.setColour (sk.gridOn.withAlpha (alpha));
                        g.fillRoundedRectangle (r.reduced (3.f), 2.f);
                    }
                    break;
                case Note:
                {
                    const float frac = (float) st.note / 11.f;
                    auto bar = r.reduced (3.f);
                    bar = bar.withTrimmedTop (bar.getHeight() * (1.f - (0.15f + 0.85f * frac)));
                    g.setColour ((st.gate ? sk.gridOn : sk.gridLine).withAlpha ((tied ? 0.18f : 0.35f) * alpha));
                    g.fillRect (bar);
                    g.setColour ((st.gate && ! tied ? sk.gridOn : sk.legendDim).withAlpha (alpha));
                    g.drawText (tied ? juce::String ("~") : juce::String (noteNames[st.note]), r, juce::Justification::centred);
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
                case Tie:
                    if (tied) { g.setColour (sk.gridOn.withAlpha (0.6f * alpha)); g.drawText ("TIE", r, juce::Justification::centred); }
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

        g.setColour (sk.legendDim.withAlpha (alpha));
        g.setFont (panelFont (8.5f));
        g.drawText (juce::String (idx + 1), cell (0, c).withY (0.f).withHeight (kNumberStrip + 1.f), juce::Justification::centred);
    }
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    int lane, col;
    dragLane = -1; tieEnd = -1;
    if (! hit (e.position, lane, col)) return;

    const int pat = patternIndex(), idx = page * 16 + col;
    proc.snapshotPatterns();                         // one undo step per gesture (coalesced on mouse-up)
    dragOrig = proc.bank.getPattern (pat);
    Step st = dragOrig[(size_t) idx];

    switch (lane)
    {
        case Gate:
            if (st.tie) { st.tie = false; }          // clicking a sustained cell re-articulates it
            else        { st.gate = ! st.gate; }
            break;
        case Accent: case Slide: case Tie:
            // The first cell decides: starting on an empty cell paints, on a lit one erases.
            paintValue = ! (lane == Accent ? st.accent : lane == Slide ? st.slide : (st.gate && st.tie));
            dragLane = lane; lastPaintCol = col;
            paintSteps (idx, idx);
            if (onInfo) onInfo (juce::String (laneName[lane]) + (paintValue ? " ON: STEP " : " OFF: STEP ") + juce::String (idx + 1));
            return;
        case Ratchet: st.ratchet = st.ratchet % 4 + 1; break;
        case Note:    dragStartValue = st.note;   break;
        case Octave:  dragStartValue = st.octave; break;
        case Prob:    dragStartValue = st.prob;   break;
        default: break;
    }
    if (e.mods.isPopupMenu() && lane == Note) { st.note = 0; st.octave = 0; }

    dragLane = lane; dragCol = col; dragStartY = e.position.y;
    proc.bank.set (pat, idx, st);
    dragOrig[(size_t) idx] = st;
    if (onInfo) onInfo (juce::String ("STEP ") + juce::String (idx + 1));
    repaint();
}

void StepGrid::paintSteps (int from, int to)
{
    const int pat = patternIndex();
    auto p = proc.bank.getPattern (pat);
    for (int i = juce::jmin (from, to); i <= juce::jmax (from, to); ++i)
    {
        auto& st = p[(size_t) i];
        if      (dragLane == Accent) st.accent = paintValue;
        else if (dragLane == Slide)  st.slide  = paintValue;
        else if (dragLane == Tie && i > 0) { st.tie = paintValue; if (paintValue) st.gate = true; }
    }
    // A tied step sustains the note before it, so it always carries that pitch,
    // whichever direction the drag went.
    if (dragLane == Tie)
        for (int i = 1; i < kMaxSteps; ++i)
            if (p[(size_t) i].gate && p[(size_t) i].tie)
            {
                p[(size_t) i].note   = p[(size_t) i - 1].note;
                p[(size_t) i].octave = p[(size_t) i - 1].octave;
            }
    proc.bank.setPattern (pat, p);
    repaint();
}

void StepGrid::mouseDrag (const juce::MouseEvent& e)
{
    const int pat = patternIndex();

    if (dragLane == Accent || dragLane == Slide || dragLane == Tie)
    {
        const int c = colAt (e.position.x);
        if (c == lastPaintCol) return;
        paintSteps (page * 16 + lastPaintCol, page * 16 + c);     // covers cells a fast drag jumps over
        lastPaintCol = c;
        if (onInfo) onInfo (juce::String (laneName[dragLane]) + (paintValue ? " ON: STEP " : " OFF: STEP ") + juce::String (page * 16 + c + 1));
        return;
    }

    if (dragLane == Gate)
    {
        // drag right across the gate lane = tie the note over 2, 3 ... steps
        const int startIdx = page * 16 + dragCol;
        const int endIdx = page * 16 + colAt (e.position.x);
        if (endIdx == tieEnd) return;
        tieEnd = endIdx;
        auto p = dragOrig;
        if (endIdx > startIdx && p[(size_t) startIdx].gate)
        {
            const Step head = p[(size_t) startIdx];
            for (int i = startIdx + 1; i <= endIdx && i < kMaxSteps; ++i)
            {
                Step t = head; t.tie = true; t.gate = true; t.accent = false; t.slide = false; t.ratchet = 1; t.prob = 100;
                p[(size_t) i] = t;
            }
            if (onInfo) onInfo ("TIE " + juce::String (startIdx + 1) + "-" + juce::String (endIdx + 1));
        }
        proc.bank.setPattern (pat, p);
        repaint();
        return;
    }

    if (dragLane != Note && dragLane != Octave && dragLane != Prob) return;
    const int idx = page * 16 + dragCol;
    Step st = proc.bank.get (pat, idx);
    const float dy = dragStartY - e.position.y;

    if (dragLane == Note)   st.note   = juce::jlimit (0, 11, dragStartValue + (int) (dy / 6.f));
    if (dragLane == Octave) st.octave = juce::jlimit (-2, 2, dragStartValue + (int) (dy / 18.f));
    if (dragLane == Prob)   st.prob   = juce::jlimit (0, 100, dragStartValue + (int) dy);

    proc.bank.set (pat, idx, st);

    // a tied note keeps one pitch: propagate along its sustain
    if (dragLane == Note || dragLane == Octave)
        for (int i = idx + 1; i < kMaxSteps; ++i)
        {
            Step t = proc.bank.get (pat, i);
            if (! (t.gate && t.tie)) break;
            t.note = st.note; t.octave = st.octave;
            proc.bank.set (pat, i, t);
        }
    repaint();
}

void StepGrid::mouseUp (const juce::MouseEvent&)
{
    if (dragLane >= 0) proc.patternsChanged();
    dragLane = -1; tieEnd = -1;
}

// ======================================================================= StepStrip
StepStrip::StepStrip (PhotonProcessor& p) : proc (p) {}

int StepStrip::patternIndex() const
{
    return juce::jlimit (0, kNumPatterns - 1, (int) proc.apvts.getRawParameterValue (pid::seqPattern)->load() - 1);
}

juce::int64 StepStrip::signature() const
{
    const int pat = proc.isSeqRunning() ? proc.getPlayingPattern() : patternIndex();
    juce::int64 h = mixSig (mixSig (pat + 1, page), (int) proc.apvts.getRawParameterValue (pid::seqLength)->load());
    h = mixSig (h, proc.isSeqRunning() ? proc.getPlayingStep() : -1);
    for (int i = page * 16; i < page * 16 + 16; ++i) h = mixSig (h, proc.bank.get (pat, i).pack());
    return h;
}

void StepStrip::timerCallback()
{
    page = proc.isSeqRunning() ? juce::jlimit (0, 3, juce::jmax (0, proc.getPlayingStep()) / 16) : 0;
    const auto sig = signature();
    if (sig != lastSignature) { lastSignature = sig; repaint(); }
}

void StepStrip::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    const int pat = proc.isSeqRunning() ? proc.getPlayingPattern() : patternIndex();
    const int len = (int) proc.apvts.getRawParameterValue (pid::seqLength)->load();
    const int playing = proc.isSeqRunning() ? proc.getPlayingStep() : -1;
    const float w = (float) getWidth() / 16.f;

    for (int c = 0; c < 16; ++c)
    {
        const int idx = page * 16 + c;
        const Step st = proc.bank.get (pat, idx);
        const float alpha = idx < len ? 1.f : 0.3f;
        auto cell = juce::Rectangle<float> ((float) c * w, 0.f, w, (float) getHeight()).reduced (4.f, 0.f);

        g.setFont (panelFont (11.f));
        g.setColour ((c % 4 == 0 ? s.legend : s.legendDim).withAlpha (alpha));
        g.drawText (juce::String (idx + 1), cell.removeFromTop (16.f), juce::Justification::centred);

        auto pad = cell.reduced (0.f, 2.f);
        g.setColour (s.buttonEdge.withAlpha (alpha));
        g.fillRoundedRectangle (pad, 5.f);
        auto light = pad.reduced (4.f);
        const auto lit = s.ledOn;
        g.setColour ((! st.gate ? s.ledOff : st.tie ? lit.withMultipliedAlpha (0.45f) : lit).withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (light, 3.f);
        if (st.gate && st.accent)                             // accent: bright bar on top, slide: bar below
        {
            g.setColour (juce::Colours::white.withAlpha (0.9f * alpha));
            g.fillRoundedRectangle (light.removeFromTop (6.f), 2.f);
        }
        if (st.gate && st.slide)
        {
            g.setColour (s.gridSlide.withAlpha (alpha));
            g.fillRoundedRectangle (light.removeFromBottom (5.f), 2.f);
        }
        if (idx == playing)
        {
            g.setColour (s.legend);
            g.drawRoundedRectangle (pad.reduced (1.f), 5.f, 2.5f);
        }
    }
}

void StepStrip::mouseDown (const juce::MouseEvent& e)
{
    const int c = juce::jlimit (0, 15, (int) (e.position.x / juce::jmax (1.f, (float) getWidth() / 16.f)));
    const int pat = proc.isSeqRunning() ? proc.getPlayingPattern() : patternIndex();
    proc.snapshotPatterns();
    Step st = proc.bank.get (pat, page * 16 + c);
    st.gate = ! st.gate; st.tie = false;
    proc.bank.set (pat, page * 16 + c, st);
    proc.patternsChanged();
    repaint();
}

// ===================================================================== MidiDragPad
MidiDragPad::MidiDragPad (PhotonProcessor& p) : proc (p)
{
    setTooltip ("Drag onto a DAW track to drop the current pattern as a MIDI clip (ties, slides and accents included)");
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void MidiDragPad::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    g.setColour (s.buttonEdge); g.fillRoundedRectangle (r, 3.f);
    auto face = r.reduced (2.f);
    g.setColour (dragging ? s.ledOn.withAlpha (0.35f) : s.oledBg);
    g.fillRoundedRectangle (face, 2.f);
    g.setColour (s.oledText);
    g.setFont (panelFont (11.f));
    g.drawFittedText ("DRAG MIDI", face.toNearestInt(), juce::Justification::centred, 1);
}

juce::File MidiDragPad::writeClip() const
{
    const int pat = juce::jlimit (0, kNumPatterns - 1, (int) proc.apvts.getRawParameterValue (pid::seqPattern)->load() - 1);
    auto val = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    const auto mf = toMidiFile (proc.bank.getPattern (pat), (int) val (pid::seqLength), (int) val (pid::seqRate),
                                (int) val (pid::seqTrans), val (pid::seqSwing));

    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Neptune Photon 333");
    dir.createDirectory();
    auto f = dir.getChildFile ("Photon333 Pattern " + juce::String (pat + 1).paddedLeft ('0', 2) + ".mid");
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (os.openedOk()) { mf.writeTo (os); os.flush(); }
    return f;
}

void MidiDragPad::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    repaint();
    const auto f = writeClip();
    if (f.existsAsFile())
    {
        if (onInfo) onInfo ("MIDI CLIP: " + f.getFileName());
        juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (f.getFullPathName()), false, this,
                                                                   [safe = juce::Component::SafePointer<MidiDragPad> (this)]
                                                                   { if (safe != nullptr) { safe->dragging = false; safe->repaint(); } });
    }
    else if (onInfo) onInfo ("COULD NOT WRITE MIDI CLIP");
}
} // namespace Photon
