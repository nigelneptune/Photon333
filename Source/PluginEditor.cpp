#include "PluginEditor.h"
#include "Parameters.h"

using namespace Photon;

// =============================================================================== Panel
PhotonPanel::PhotonPanel (PhotonProcessor& p, SkinLookAndFeel& l)
    : proc (p), lnf (l), oled (p), grid (p)
{
    touch = [this] (const juce::String& id) { touched (id); };
    auto& s = proc.apvts;
    auto K = [&] (const char* id, const char* legend) { return make<Knob> (s, id, legend, touch); };
    auto S = [&] (const char* id, const char* legend, juce::StringArray o) { return make<ChoiceSwitch> (s, id, legend, o, touch); };
    auto B = [&] (const char* id, const char* text) { return make<LedButton> (s, id, text, touch); };

    // ---- Row 1: OSCILLATOR A | DECAY | AMPLIFIER ---------------------------------------
    rows.push_back ({ { "OSCILLATOR A", { 20, 66, 470, 150 } },
        { S (pid::oscACtrl, "Control", { "Keyed", "Fixed" }), K (pid::oscAPitch, "Pitch"), K (pid::oscAFine, "Fine"),
          K (pid::oscAShape, "Shape"), K (pid::oscALevel, "Level"), K (pid::oscASub, "Sub Level") } });
    rows.push_back ({ { "DECAY", { 500, 66, 170, 150 } },
        { K (pid::accDecay, "Accent Decay"), K (pid::mainDecay, "Main Decay") } });
    rows.push_back ({ { "AMPLIFIER", { 680, 66, 780, 150 } },
        { S (pid::ampShape, "Shape", { "Env", "Gate" }), S (pid::bassBoost, "Bass", { "Normal", "Boost" }),
          S (pid::odType, "Gain Type", { "Normal", "Phase" }), K (pid::overdrive, "Overdrive"),
          K (pid::ampAccent, "Accent"), K (pid::volume, "Volume") } });

    // ---- Row 2: OSCILLATOR B | NOISE | FILTER --------------------------------------------
    rows.push_back ({ { "OSCILLATOR B", { 20, 224, 540, 150 } },
        { S (pid::oscBCtrl, "Control", { "Keyed", "Fixed" }), K (pid::oscBPitch, "Pitch"), K (pid::oscBFine, "Detune"),
          K (pid::oscBShape, "Shape"), K (pid::oscBLevel, "Level"), K (pid::oscBSub, "Sub Level"), B (pid::hardSync, "SYNC") } });
    rows.push_back ({ { "NOISE", { 570, 224, 100, 150 } }, { K (pid::noiseLevel, "Level") } });
    rows.push_back ({ { "FILTER", { 680, 224, 780, 150 } },
        { K (pid::fltGain, "Gain"), S (pid::fltSlope, "Slope", { "3 Pole", "7 Pole" }), K (pid::fltCutoff, "Cutoff"),
          K (pid::fltRes, "Resonance"), K (pid::fltResMax, "Res Max"), K (pid::fltAccent, "Accent"), K (pid::hpfCutoff, "HPF Cutoff") } });

    // ---- Row 3: GLIDE | PITCH MOD | FILTER MOD | LFO ------------------------------------------
    rows.push_back ({ { "GLIDE", { 20, 382, 100, 150 } }, { K (pid::glideTime, "Time") } });
    rows.push_back ({ { "PITCH MODULATION", { 130, 382, 500, 150 } },
        { K (pid::pmShapeBA, "Shape B>A"), K (pid::pmAmtBA, "Amount B>A"), K (pid::pmShapeAB, "Shape A>B"),
          K (pid::pmAmtAB, "Amount A>B"), K (pid::pmDecay, "Decay"), K (pid::pmEnvAmt, "Amount") } });
    rows.push_back ({ { "FILTER MODULATION", { 640, 382, 500, 150 } },
        { S (pid::fmType, "Type", { "Off", "Normal", "Warp" }), K (pid::fmCvAmt, "CV Amount"), K (pid::fmShapeB, "Osc B Shape"),
          K (pid::fmAmtB, "Osc B Amount"), K (pid::fenvDecay, "Env Decay"), K (pid::fenvAmt, "Env Amount") } });
    rows.push_back ({ { "LFO  (TEMPO SYNC)", { 1150, 382, 310, 150 } },
        { K (pid::lfoRate, "Rate"), K (pid::lfoShape, "Shape"), K (pid::lfoDest, "Dest"), K (pid::lfoAmt, "Amount") } });

    // ---- Sequencer strip ------------------------------------------------------------------------
    rows.push_back ({ { "CLOCK", { 20, 546, 330, 150 } },
        { B (pid::seqRun, "RUN"), B (pid::seqSync, "HOST SYNC"), K (pid::seqTempo, "Tempo"), K (pid::seqSwing, "Swing") } });
    rows.push_back ({ { "PATTERN", { 20, 704, 330, 150 } },
        { K (pid::seqRate, "Rate"), K (pid::seqLength, "Length"), K (pid::seqTrans, "Transpose"), B (pid::seqKeyTrans, "KEY TRANS") } });

    remixButton = B (pid::remixOn, "ACTIVE");
    remixButton->onClick = [this]
    {
        touched (pid::remixOn);
        if (remixButton->getToggleState()) proc.bumpRemixSeed();   // every activation = a fresh remix
    };
    rows.push_back ({ { "REMIX", { 360, 704, 240, 150 } },
        { K (pid::remixX, "X Axis"), remixButton, K (pid::remixY, "Y Axis") } });

    extraSections.push_back ({ "INFORMATION", { 360, 546, 420, 150 } });
    extraSections.push_back ({ "EDIT", { 610, 704, 170, 150 } });
    extraSections.push_back ({ "STEP EDITOR", { 790, 546, 670, 248 } });
    extraSections.push_back ({ "PATTERN SELECT", { 790, 802, 670, 52 } });

    addAndMakeVisible (oled);
    addAndMakeVisible (grid);

    for (int i = 0; i < kNumPatterns; ++i)
    {
        auto* b = patternButtons.add (new juce::TextButton (juce::String (i + 1)));
        b->onClick = [this, i] { selectPattern (i); };
        addAndMakeVisible (b);
    }
    for (int i = 0; i < 4; ++i)
    {
        auto* b = pageButtons.add (new juce::TextButton (juce::String (i * 16 + 1) + "-" + juce::String (i * 16 + 16)));
        b->onClick = [this, i] { grid.setPage (i); for (int k = 0; k < 4; ++k) pageButtons[k]->setToggleState (k == i, juce::dontSendNotification); };
        addAndMakeVisible (b);
    }
    pageButtons[0]->setToggleState (true, juce::dontSendNotification);

    int t = 0;
    for (auto* name : { "CLEAR", "COPY", "PASTE", "ROTATE" })
    {
        auto* b = toolButtons.add (new juce::TextButton (name));
        b->onClick = [this, t] { patternTool (t); };
        addAndMakeVisible (b);
        ++t;
    }

    // ---- header ------------------------------------------------------------------------------
    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); oled.repaint(); };
    addAndMakeVisible (presetBox);

    skinBox.addItemList (skinNames(), 1);
    skinBox.setSelectedId (proc.getSkin() + 1, juce::dontSendNotification);
    skinBox.onChange = [this] { applySkin (skinBox.getSelectedId() - 1, true); };
    addAndMakeVisible (skinBox);

    applySkin (proc.getSkin(), false);
    startTimerHz (30);
}

PhotonPanel::~PhotonPanel() { stopTimer(); }

void PhotonPanel::applySkin (int index, bool animate)
{
    if (animate && getWidth() > 0)
    {
        fadeSnapshot = createComponentSnapshot (getLocalBounds(), true, 1.f);
        fadeAlpha = 1.f;
    }
    proc.setSkin (index);
    lnf.setSkin (getSkin (index));
    sendLookAndFeelChange();
    repaint();
}

void PhotonPanel::selectPattern (int index)
{
    if (auto* p = proc.apvts.getParameter (pid::seqPattern))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) (index + 1)));
        p->endChangeGesture();
    }
    touched (pid::seqPattern);
}

void PhotonPanel::patternTool (int tool)
{
    const int pat = juce::jlimit (0, kNumPatterns - 1, (int) proc.apvts.getRawParameterValue (pid::seqPattern)->load() - 1);
    const int len = (int) proc.apvts.getRawParameterValue (pid::seqLength)->load();
    switch (tool)
    {
        case 0: proc.bank.clearPattern (pat); break;
        case 1: for (int i = 0; i < kMaxSteps; ++i) clipboard[(size_t) i] = proc.bank.get (pat, i); clipboardValid = true; break;
        case 2: if (clipboardValid) for (int i = 0; i < kMaxSteps; ++i) proc.bank.set (pat, i, clipboard[(size_t) i]); break;
        case 3:
        {
            const Step first = proc.bank.get (pat, 0);
            for (int i = 0; i < len - 1; ++i) proc.bank.set (pat, i, proc.bank.get (pat, i + 1));
            proc.bank.set (pat, len - 1, first);
            break;
        }
        default: break;
    }
    proc.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    grid.repaint();
}

void PhotonPanel::timerCallback()
{
    // pattern-select LEDs: lit = selected (edit/cue) pattern
    const int sel = (int) proc.apvts.getRawParameterValue (pid::seqPattern)->load() - 1;
    if (sel != lastPattern)
    {
        lastPattern = sel;
        for (int i = 0; i < patternButtons.size(); ++i)
            patternButtons[i]->setToggleState (i == sel, juce::dontSendNotification);
    }

    if (fadeAlpha > 0.f)
    {
        fadeAlpha = juce::jmax (0.f, fadeAlpha - 0.12f);
        if (fadeAlpha <= 0.f) fadeSnapshot = {};
        repaint();
    }

    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

void PhotonPanel::resized()
{
    for (auto& [sec, comps] : rows)
    {
        auto area = sec.area.withTrimmedTop (24).reduced (6, 2);
        const int n = (int) comps.size();
        const int w = area.getWidth() / juce::jmax (1, n);
        for (int i = 0; i < n; ++i)
        {
            auto cell = juce::Rectangle<int> (area.getX() + i * w, area.getY(), w, area.getHeight());
            if (dynamic_cast<juce::TextButton*> (comps[(size_t) i]) != nullptr)
                comps[(size_t) i]->setBounds (cell.withSizeKeepingCentre (juce::jmin (w - 8, 74), 46).translated (0, -6));
            else
                comps[(size_t) i]->setBounds (cell.withSizeKeepingCentre (juce::jmin (w, 82), juce::jmin (area.getHeight(), 112)));
        }
    }

    oled.setBounds (extraSections[0].area.withTrimmedTop (24).reduced (6, 4));

    auto edit = extraSections[1].area.withTrimmedTop (26).reduced (6, 4);
    for (int i = 0; i < 4; ++i)
        pageButtons[i]->setBounds (edit.getX() + (i % 2) * (edit.getWidth() / 2), edit.getY() + (i / 2) * 30, edit.getWidth() / 2 - 4, 28);
    for (int i = 0; i < 4; ++i)
        toolButtons[i]->setBounds (edit.getX() + (i % 2) * (edit.getWidth() / 2), edit.getY() + 62 + (i / 2) * 30, edit.getWidth() / 2 - 4, 28);

    grid.setBounds (extraSections[2].area.withTrimmedTop (24).reduced (6, 4));

    auto pats = extraSections[3].area.withTrimmedTop (2).reduced (6, 2);
    const int pw = pats.getWidth() / kNumPatterns;
    for (int i = 0; i < kNumPatterns; ++i)
        patternButtons[i]->setBounds (pats.getX() + i * pw, pats.getY(), pw - 4, pats.getHeight());

    presetBox.setBounds (W - 560, 14, 300, 28);
    skinBox.setBounds (W - 240, 14, 220, 28);
}

void PhotonPanel::paint (juce::Graphics& g)
{
    const auto& s = lnf.skin();
    auto r = getLocalBounds().toFloat();

    g.setGradientFill (juce::ColourGradient (s.panelTop, 0.f, 0.f, s.panelBottom, 0.f, r.getBottom(), false));
    g.fillRect (r);

    if (s.brushed)
    {
        juce::Random rng (1997);
        for (int i = 0; i < 420; ++i)
        {
            const float y = rng.nextFloat() * r.getHeight();
            g.setColour (s.brushStreak.withMultipliedAlpha (0.4f + rng.nextFloat()));
            g.drawHorizontalLine ((int) y, rng.nextFloat() * r.getWidth() * 0.5f, r.getWidth() * (0.5f + rng.nextFloat() * 0.5f));
        }
    }

    // brand
    g.setColour (s.legend);
    g.setFont (panelFont (26.f));
    g.drawText ("NEPTUNE", 24, 10, 220, 38, juce::Justification::centredLeft);
    g.setFont (panelFont (12.f, false));
    g.setColour (s.legendDim);
    g.drawText ("PRECISION AUDIOWARE  /  MONOPHONIC ANALOG-MODELLED BASSLINE", 200, 10, 520, 38, juce::Justification::centredLeft);
    g.setColour (s.legend);
    g.setFont (panelFont (34.f));
    g.drawText ("PHOTON 333", juce::Rectangle<int> (W - 270, H - 46, 250, 40), juce::Justification::centredRight);

    // section title bars (hardware style)
    auto drawSection = [&] (const Section& sec)
    {
        auto area = sec.area;
        auto bar = area.removeFromTop (18).toFloat();
        g.setColour (s.sectionBar);
        g.fillRect (bar.withHeight (2.f));
        auto label = bar.withSizeKeepingCentre (juce::jmin (bar.getWidth() - 8.f, (float) sec.title.length() * 9.f + 26.f), 16.f);
        g.fillRect (label);
        g.setColour (s.sectionText);
        g.setFont (panelFont (11.f));
        g.drawText (sec.title, label, juce::Justification::centred);
    };
    for (auto& row : rows) drawSection (row.first);
    for (auto& sec : extraSections) drawSection (sec);
}

void PhotonPanel::paintOverChildren (juce::Graphics& g)
{
    if (fadeAlpha > 0.f && fadeSnapshot.isValid())
    {
        g.setOpacity (fadeAlpha);
        g.drawImage (fadeSnapshot, getLocalBounds().toFloat());
    }
}

// ============================================================================== Editor
PhotonEditor::PhotonEditor (PhotonProcessor& p)
    : AudioProcessorEditor (p), panel (p, lnf)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (panel);

    setResizable (true, true);
    setResizeLimits (PhotonPanel::W / 2, PhotonPanel::H / 2, PhotonPanel::W * 3 / 2, PhotonPanel::H * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) PhotonPanel::W / (double) PhotonPanel::H);
    setSize (juce::roundToInt (PhotonPanel::W * 0.85), juce::roundToInt (PhotonPanel::H * 0.85));
}

PhotonEditor::~PhotonEditor() { setLookAndFeel (nullptr); }

void PhotonEditor::resized()
{
    const float scale = (float) getWidth() / (float) PhotonPanel::W;
    panel.setBounds (0, 0, PhotonPanel::W, PhotonPanel::H);
    panel.setTransform (juce::AffineTransform::scale (scale));
}
