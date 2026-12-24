#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace Photon;

// =============================================================================== Panel
PhotonPanel::PhotonPanel (PhotonProcessor& p, SkinLookAndFeel& l)
    : PanelBase (p, l), oled (p), grid (p), monitor (p), dragPad (p), about (p),
      browser (p, [this] (const LibraryPattern& lp) { loadLibraryPattern (lp); })
{
    touch = [this] (const juce::String& id) { touched (id); };
    paramMenu = [this] (const juce::String& id) { showParamMenu (id); };
    auto& s = proc.apvts;
    auto K = [this] (const char* id, const char* legend) { return knob (id, legend); };
    auto V = [this] (const char* id, const char* legend) { return waveKnob (id, legend); };       // saw / square icons
    auto S = [this] (const char* id, const char* legend, juce::StringArray o) { return choice (id, legend, o); };
    auto E = [this] (const char* id, const char* legend, juce::StringArray o) { return envelopeSwitch (id, legend, o); };
    auto B = [this] (const char* id, const char* text) { return button (id, text); };
    auto M = [&] (const char* id, const char* text) { return make<MomentaryButton> (s, id, text, touch, paramMenu); };

    // ---- Row 1: OSCILLATOR A | DECAY | AMPLIFIER ---------------------------------------
    rows.push_back ({ { "OSCILLATOR A", { 20, 66, 470, 134 } },
        { S (pid::oscACtrl, "Control", { "Keyed", "Fixed" }), K (pid::oscAPitch, "Pitch"), K (pid::oscAFine, "Fine"),
          V (pid::oscAShape, "Shape"), K (pid::oscALevel, "Level"), K (pid::oscASub, "Sub Level") } });
    rows.push_back ({ { "DECAY", { 500, 66, 170, 134 } },
        { K (pid::accDecay, "Acc Decay"), K (pid::mainDecay, "Main Decay") } });
    rows.push_back ({ { "AMPLIFIER", { 680, 66, 780, 134 } },
        { E (pid::ampShape, "Shape", { "Env", "Gate" }), S (pid::bassBoost, "Bass", { "Normal", "Boost" }),
          S (pid::odType, "Gain Type", { "Normal", "Phase" }), K (pid::overdrive, "Overdrive"),
          K (pid::ampAccent, "Accent"), K (pid::ampSustain, "Sustain"), K (pid::ampRelease, "Release"), K (pid::volume, "Volume") } });

    // ---- Row 2: OSCILLATOR B | NOISE | FILTER --------------------------------------------
    rows.push_back ({ { "OSCILLATOR B", { 20, 206, 500, 134 } },
        { S (pid::oscBCtrl, "Control", { "Keyed", "Fixed" }), K (pid::oscBPitch, "Pitch"), K (pid::oscBFine, "Detune"),
          V (pid::oscBShape, "Shape"), K (pid::oscBLevel, "Level"), K (pid::oscBSub, "Sub Level"), B (pid::hardSync, "SYNC") } });
    rows.push_back ({ { "NOISE / DRIFT", { 530, 206, 140, 134 } }, { K (pid::noiseLevel, "Noise"), K (pid::oscDrift, "Drift") } });
    rows.push_back ({ { "FILTER", { 680, 206, 780, 134 } },
        { K (pid::fltGain, "Gain"), S (pid::fltSlope, "Slope", { "3 Pole", "7 Pole" }), K (pid::fltCutoff, "Cutoff"),
          K (pid::fltRes, "Resonance"), K (pid::fltResMax, "Res Max"), K (pid::fltAccent, "Accent"), K (pid::hpfCutoff, "HPF Cutoff") } });

    // ---- Row 3: GLIDE | PITCH MOD | FILTER MOD | LFO ------------------------------------------
    rows.push_back ({ { "GLIDE", { 20, 346, 100, 134 } }, { K (pid::glideTime, "Time") } });
    rows.push_back ({ { "PITCH MODULATION", { 130, 346, 500, 134 } },
        { V (pid::pmShapeBA, "Shape B>A"), K (pid::pmAmtBA, "Amount B>A"), V (pid::pmShapeAB, "Shape A>B"),
          K (pid::pmAmtAB, "Amount A>B"), K (pid::pmDecay, "Decay"), K (pid::pmEnvAmt, "Amount") } });
    rows.push_back ({ { "FILTER MODULATION", { 640, 346, 500, 134 } },
        { S (pid::fmType, "Type", { "Off", "Normal", "Warp" }), K (pid::fmCvAmt, "CV Amount"), V (pid::fmShapeB, "B Shape"),
          K (pid::fmAmtB, "B Amount"), K (pid::fenvDecay, "Env Decay"), K (pid::fenvAmt, "Env Amount") } });
    rows.push_back ({ { "LFO  (TEMPO SYNC)", { 1150, 346, 310, 134 } },
        { K (pid::lfoRate, "Rate"), K (pid::lfoShape, "Shape"), K (pid::lfoDest, "Dest"), K (pid::lfoAmt, "Amount") } });

    // ---- Row 4: ENVELOPE | MONITOR | 777 / 303 MODS | PERFORMANCE | OUTPUT ----------------------
    rows.push_back ({ { "ENVELOPE", { 20, 486, 440, 134 } },
        { E (pid::envMode, "Mode", { "303", "Blip" }), K (pid::ampAttack, "Attack"), K (pid::envCurve, "Curve"),
          K (pid::fenvSustain, "Flt Sustain"), K (pid::accFltDecay, "Acc Flt Dec"), B (pid::oscRetrig, "TIGHT") } });
    extraSections.push_back ({ "MONITOR", { 470, 486, 240, 134 } });
    rows.push_back ({ { "777 / 303 MODS", { 720, 486, 310, 134 } },
        { B (pid::modEnvPlus, "ENV MOD+"), B (pid::modAccPlus, "ACCENT+"), K (pid::modRubber, "Rubber"),
          K (pid::preDrive, "Pre Drive"), B (pid::modZeroGlide, "0 GLIDE") } });
    rows.push_back ({ { "MANUAL", { 1040, 486, 110, 134 } },
        { M (pid::manAccent, "ACC"), M (pid::manSlide, "SLIDE") } });
    rows.push_back ({ { "STEREO", { 1160, 486, 120, 134 } }, { K (pid::stereoSpread, "Spread"), K (pid::outWidth, "Width") } });
    rows.push_back ({ { "OUTPUT", { 1290, 486, 170, 134 } },
        { S (pid::outBoost, "Boost", { "0 dB", "+6", "+12" }), B (pid::outLimiter, "LIMIT"),
          S (pid::osMode, "Quality", { "Eco", "HQ" }) } });

    // ---- Row 5: effects ---------------------------------------------------------------------------
    rows.push_back ({ { "DISTORTION", { 20, 626, 480, 134 } },
        { B (pid::distOn, "ON"), K (pid::distType, "Type"), K (pid::distDrive, "Drive"), K (pid::distTone, "Tone"),
          K (pid::distMix, "Mix"), K (pid::distTrim, "Trim") } });
    rows.push_back ({ { "CHORUS", { 510, 626, 380, 134 } },
        { B (pid::chorusOn, "ON"), K (pid::chorusStyle, "Style"), K (pid::chorusRate, "Rate"), K (pid::chorusDepth, "Depth"),
          K (pid::chorusMix, "Blend") } });
    rows.push_back ({ { "PHASER", { 900, 626, 370, 134 } },
        { B (pid::phaserOn, "ON"), K (pid::phaserRate, "Rate"), K (pid::phaserDepth, "Depth"), K (pid::phaserFb, "Feedback"),
          K (pid::phaserMix, "Mix") } });
    rows.push_back ({ { "MASTER FX", { 1280, 626, 180, 134 } }, { K (pid::fxTrim, "FX Trim"), B (pid::fxBypass, "BYPASS") } });

    // ---- Sequencer strip ------------------------------------------------------------------------
    rows.push_back ({ { "CLOCK", { 20, 772, 330, 150 } },
        { B (pid::seqRun, "RUN"), B (pid::seqSync, "HOST SYNC"), K (pid::seqTempo, "Tempo"), K (pid::seqSwing, "Swing"),
          K (pid::seqHuman, "Humanize") } });
    rows.push_back ({ { "PATTERN", { 20, 930, 330, 150 } },
        { K (pid::seqRate, "Rate"), K (pid::seqLength, "Length"), K (pid::seqChain, "Chain"), K (pid::seqTrans, "Trans"),
          B (pid::seqKeyTrans, "KEY TRANS") } });
    remixButton = B (pid::remixOn, "ACTIVE");
    remixButton->onClick = [this]
    {
        touched (pid::remixOn);
        if (remixButton->getToggleState()) proc.bumpRemixSeed();   // every activation = a fresh remix
    };
    rows.push_back ({ { "REMIX", { 360, 930, 240, 150 } },
        { K (pid::remixX, "X Axis"), remixButton, K (pid::remixY, "Y Axis") } });

    extraSections.push_back ({ "INFORMATION", { 360, 772, 420, 150 } });
    extraSections.push_back ({ "EDIT", { 610, 930, 170, 150 } });
    extraSections.push_back ({ "STEP EDITOR", { 790, 772, 670, 248 } });
    extraSections.push_back ({ "PATTERN SELECT", { 790, 1028, 670, 52 } });
    extraSections.push_back ({ "SEQUENCE TOOLS", { 20, 1092, 1160, 76 } });

    addAndMakeVisible (oled);
    addAndMakeVisible (grid);
    grid.onInfo = [this] (const juce::String& t) { info (t); };
    monitor.onTouch = [this] (const juce::String& id) { touched (id); };
    addAndMakeVisible (monitor);

    for (int i = 0; i < kNumPatterns; ++i)
    {
        auto* b = patternButtons.add (new juce::TextButton (juce::String (i + 1)));
        b->setTooltip ("Select pattern " + juce::String (i + 1) + " (cued at the loop point while playing)");
        b->onClick = [this, i] { selectPattern (i); };
        addAndMakeVisible (b);
    }
    for (int i = 0; i < 4; ++i)
    {
        auto* b = pageButtons.add (new juce::TextButton (juce::String (i * 16 + 1) + "-" + juce::String (i * 16 + 16)));
        b->onClick = [this, i] { setPage (i); };
        addAndMakeVisible (b);
    }
    setPage (proc.getGridPage());

    int t = 0;
    for (auto* name : { "CLEAR", "COPY", "PASTE", "ROTATE" })
    {
        auto* b = toolButtons.add (new juce::TextButton (name));
        b->onClick = [this, t] { patternTool (t); };
        addAndMakeVisible (b);
        ++t;
    }

    // ---- sequence tools row -------------------------------------------------------------------
    auto tool = [this] (const char* text, const char* tip, std::function<void()> fn)
    {
        auto* b = seqTools.add (new ActionButton (text, tip, std::move (fn)));
        addAndMakeVisible (b);
        return b;
    };
    undoButton = tool ("UNDO", "Undo the last pattern edit", [this] { undo(); });
    redoButton = tool ("REDO", "Redo", [this] { redo(); });
    tool ("< NUDGE", "Shift the pattern one step left (within the loop)", [this] { nudge (-1); });
    tool ("NUDGE >", "Shift the pattern one step right (within the loop)", [this] { nudge (1); });
    tool ("RND", "Generate a new random line using the scale, root and density settings", [this] { randomizePattern(); });
    tool ("BAKE REMIX", "Write the current X/Y remix into the pattern (undoable)", [this] { bakeRemix(); });
    tool ("BROWSE", "Open the pattern library (factory, 777 Patterns, imported, favourites)",
          [this] { showBrowser(); });
    tool ("IMPORT .SYX", "Import an FR-777 pattern bank SysEx dump", [this] { importSysex(); });

    scaleBox.addItemList (rndScaleNames(), 1);
    rootBox.addItemList ({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scaleBox.setTooltip ("RND scale");
    rootBox.setTooltip ("RND root note");
    scaleAtt = std::make_unique<APVTS::ComboBoxAttachment> (s, pid::rndScale, scaleBox);
    rootAtt  = std::make_unique<APVTS::ComboBoxAttachment> (s, pid::rndRoot, rootBox);
    densitySlider.setSliderStyle (juce::Slider::LinearBar);
    densitySlider.setTextValueSuffix ("% density");
    densitySlider.setTooltip ("RND note density");
    densityAtt = std::make_unique<APVTS::SliderAttachment> (s, pid::rndDensity, densitySlider);
    for (auto* c : std::initializer_list<juce::Component*> { &scaleBox, &rootBox, &densitySlider }) addAndMakeVisible (c);

    addAndMakeVisible (dragPad);
    dragPad.onInfo = [this] (const juce::String& t2) { info (t2); };

    // ---- header ------------------------------------------------------------------------------
    emblem.onClick = [this] { showAbout(); };
    addAndMakeVisible (emblem);

    abA.setTooltip ("A/B compare: slot A");
    abB.setTooltip ("A/B compare: slot B");
    abCopy.setTooltip ("Copy A -> B");
    abA.onClick = [this] { proc.selectAB (0); info ("A/B: SLOT A"); };
    abB.onClick = [this] { proc.selectAB (1); info ("A/B: SLOT B"); };
    abCopy.onClick = [this] { proc.copyAToB(); info ("COPIED A -> B"); };
    menuButton.setTooltip ("Utilities: output boost, UI scale, skins, MIDI learn, panic, presets, about");
    menuButton.onClick = [this] { showMainMenu(); };
    basicButton.setTooltip ("Basic Mode: a lean front panel with the core controls and sixteen step lights");
    basicButton.onClick = [this] { if (onBasicMode) onBasicMode (true); };
    for (auto* b : { &abA, &abB, &abCopy, &basicButton, &menuButton }) addAndMakeVisible (b);

    skinBox.onChange = [this] { applySkin (skinBox.getSelectedId() - 1, true); };

    addChildComponent (about);
    addChildComponent (browser);

    applySkin (proc.getSkin(), false);
}

PhotonPanel::~PhotonPanel() { stopTimer(); }

void PhotonPanel::setLive (bool b)
{
    oled.setLive (b); grid.setLive (b); monitor.setLive (b);
    if (b) startTimerHz (24); else stopTimer();
}

void PhotonPanel::syncFromState()
{
    applySkin (proc.getSkin(), false);
    setPage (proc.getGridPage());
    monitor.syncFromState();
    refreshPresetBox();
}

void PhotonPanel::setPage (int page)
{
    proc.setGridPage (page);
    grid.setPage (page);
    for (int k = 0; k < pageButtons.size(); ++k) pageButtons[k]->setToggleState (k == page, juce::dontSendNotification);
}

void PhotonPanel::showAbout()
{
    if (! isVisible() && onBasicMode) onBasicMode (false);       // the overlay needs the full panel
    about.setVisible (true);
    about.toFront (true);
}

void PhotonPanel::showBrowser()
{
    if (! isVisible() && onBasicMode) onBasicMode (false);
    browser.open (true);
}

void PhotonPanel::applySkin (int index, bool animate)
{
    index = juce::jlimit (0, kNumSkins - 1, index);
    if (animate && isShowing())
    {
        fadeSnapshot = createComponentSnapshot (getLocalBounds(), true, 1.f);
        fadeAlpha = 1.f;
    }
    proc.setSkin (index);
    lnf.setSkin (getSkin (index));
    skinBox.setSelectedId (index + 1, juce::dontSendNotification);
    sendLookAndFeelChange();
    repaint();
    if (onSkinChanged) onSkinChanged();
}

int PhotonPanel::currentPattern() const
{
    return juce::jlimit (0, kNumPatterns - 1, (int) proc.apvts.getRawParameterValue (pid::seqPattern)->load() - 1);
}

int PhotonPanel::currentLength() const
{
    return juce::jlimit (1, kMaxSteps, (int) proc.apvts.getRawParameterValue (pid::seqLength)->load());
}

void PhotonPanel::selectPattern (int index)
{
    setParam (pid::seqPattern, (float) (index + 1));
    touched (pid::seqPattern);
}

// ---- pattern operations ------------------------------------------------------------------
void PhotonPanel::patternTool (int tool)
{
    const int pat = currentPattern(), len = currentLength();
    switch (tool)
    {
        case 0: proc.snapshotPatterns(); proc.bank.clearPattern (pat); proc.bank.names[(size_t) pat] = {}; info ("PATTERN CLEARED"); break;
        case 1: clipboard = proc.bank.getPattern (pat); clipboardLength = len; clipboardValid = true; info ("PATTERN COPIED"); break;
        case 2:
            if (! clipboardValid) { info ("CLIPBOARD EMPTY"); return; }
            proc.snapshotPatterns(); proc.bank.setPattern (pat, clipboard); proc.bank.names[(size_t) pat] = {}; info ("PATTERN PASTED");
            break;
        case 3: nudge (-1); return;
        default: return;
    }
    proc.patternsChanged();
    grid.repaint();
}

void PhotonPanel::nudge (int by)
{
    const int pat = currentPattern();
    proc.snapshotPatterns();
    auto steps = proc.bank.getPattern (pat);
    Photon::rotate (steps, currentLength(), by);
    proc.bank.setPattern (pat, steps);
    proc.patternsChanged();
    info (by < 0 ? "NUDGED LEFT" : "NUDGED RIGHT");
}

void PhotonPanel::randomizePattern()
{
    const int pat = currentPattern();
    proc.snapshotPatterns();
    auto steps = proc.bank.getPattern (pat);
    RndOptions o;
    o.scale   = (int) proc.apvts.getRawParameterValue (pid::rndScale)->load();
    o.root    = (int) proc.apvts.getRawParameterValue (pid::rndRoot)->load();
    o.density = proc.apvts.getRawParameterValue (pid::rndDensity)->load() * 0.01f;
    juce::Random rng;   // seeded from the system clock
    Photon::randomize (steps, currentLength(), o, rng);
    proc.bank.setPattern (pat, steps);
    proc.bank.names[(size_t) pat] = {};
    proc.patternsChanged();
    info ("RND: " + rndScaleNames()[o.scale] + " / " + rootBox.getText());
}

void PhotonPanel::bakeRemix()
{
    if (proc.apvts.getRawParameterValue (pid::remixOn)->load() < 0.5f) { info ("REMIX IS OFF - NOTHING TO BAKE"); return; }
    const int pat = currentPattern();
    proc.snapshotPatterns();
    proc.bank.setPattern (pat, proc.bakeRemix (pat));
    setParam (pid::remixOn, 0.f);
    proc.patternsChanged();
    info ("REMIX BAKED INTO PATTERN");
}

void PhotonPanel::undo()
{
    if (proc.history.undo (proc.bank)) { proc.bank.names[(size_t) currentPattern()] = {}; proc.patternsChanged(); info ("UNDO"); }
    else info ("NOTHING TO UNDO");
}

void PhotonPanel::redo()
{
    if (proc.history.redo (proc.bank)) { proc.bank.names[(size_t) currentPattern()] = {}; proc.patternsChanged(); info ("REDO"); }
    else info ("NOTHING TO REDO");
}

void PhotonPanel::loadLibraryPattern (const LibraryPattern& lp)
{
    const int pat = currentPattern();
    proc.snapshotPatterns();
    proc.bank.setPattern (pat, lp.steps);
    proc.bank.names[(size_t) pat] = lp.name;
    proc.browserState.key = lp.key();
    setParam (pid::seqLength, (float) lp.length);
    proc.patternsChanged();
    info ("LOADED " + lp.name + " -> SLOT " + juce::String (pat + 1));
}

void PhotonPanel::importSysex()
{
    chooser = std::make_unique<juce::FileChooser> ("Import FR-777 SysEx", juce::File(), "*.syx");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f == juce::File()) return;
                              proc.snapshotPatterns();
                              const auto msg = proc.importSysex (f);
                              info (msg);
                              juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "SysEx import", msg);
                              if (browser.isVisible()) browser.refresh();
                          });
}

// ---- menus ---------------------------------------------------------------------------------
void PhotonPanel::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) showMainMenu();
}

void PhotonPanel::showParamMenu (const juce::String& id)
{
    auto* p = proc.apvts.getParameter (id);
    if (p == nullptr) return;
    const int cc = proc.ccForParam (id);

    juce::PopupMenu m;
    m.addSectionHeader (p->getName (40) + "  =  " + formatParamForDisplay (*p));
    m.addItem ("MIDI Learn", [this, id] { proc.beginMidiLearn (id); info ("MIDI LEARN: MOVE A CONTROLLER"); });
    m.addItem (cc >= 0 ? "Clear MIDI mapping (CC " + juce::String (cc) + ")" : juce::String ("Clear MIDI mapping"),
               cc >= 0, false, [this, id] { proc.clearMidiMapping (id); info ("MAPPING CLEARED"); });
    if (proc.isLearning()) m.addItem ("Cancel MIDI Learn", [this] { proc.cancelMidiLearn(); });
    m.addSeparator();
    m.addItem ("Reset to default", [p] { p->beginChangeGesture(); p->setValueNotifyingHost (p->getDefaultValue()); p->endChangeGesture(); });
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition().withDeletionCheck (*this));
}

void PhotonPanel::showMainMenu()
{
    auto val = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    juce::PopupMenu m;

    juce::PopupMenu boost;
    const int b = (int) val (pid::outBoost);
    boost.addItem ("0 dB (Default)", true, b == 0, [this] { setParam (pid::outBoost, 0.f); });
    boost.addItem ("+6 dB",          true, b == 1, [this] { setParam (pid::outBoost, 1.f); });
    boost.addItem ("+12 dB",         true, b == 2, [this] { setParam (pid::outBoost, 2.f); });
    m.addSubMenu ("Output Boost", boost);

    juce::PopupMenu safety;
    safety.addItem ("Safety Limiter (-1 dBFS ceiling)", true, val (pid::outLimiter) > 0.5f,
                    [this, on = val (pid::outLimiter) > 0.5f] { setParam (pid::outLimiter, on ? 0.f : 1.f); });
    const float sp = val (pid::stereoSpread);
    for (int pct : { 0, 30, 60, 100 })
        safety.addItem ("Stereo Spread " + juce::String (pct) + "%" + (pct == 0 ? " (mono voice)" : ""), true, std::abs (sp - (float) pct) < 0.5f,
                        [this, pct] { setParam (pid::stereoSpread, (float) pct); });
    safety.addSeparator();
    const float w = val (pid::outWidth);
    for (int pct : { 0, 15, 30, 50, 100 })
        safety.addItem ("Stereo Width " + juce::String (pct) + "%" + (pct == 0 ? " (off)" : ""), true, std::abs (w - (float) pct) < 0.5f,
                        [this, pct] { setParam (pid::outWidth, (float) pct); });
    safety.addSeparator();
    const int os = (int) val (pid::osMode);
    safety.addItem ("Oversampling: Eco / Draft (2x)", true, os == 0, [this] { setParam (pid::osMode, 0.f); });
    safety.addItem ("Oversampling: HQ (4x)",          true, os == 1, [this] { setParam (pid::osMode, 1.f); });
    m.addSubMenu ("Output, Stereo & Quality", safety);

    juce::PopupMenu scale;
    for (int pct : { 75, 100, 125, 150 })
        scale.addItem (juce::String (pct) + "%", [this, pct] { if (onScale) onScale ((float) pct / 100.f); });
    scale.addItem ("Reset Size", [this] { if (onScale) onScale (0.8f); });
    m.addSubMenu ("UI Scale", scale);
    m.addItem ("Basic Mode", true, proc.isBasicMode(), [this] { if (onBasicMode) onBasicMode (! proc.isBasicMode()); });
    m.addItem ("Bypass All Effects", true, val (pid::fxBypass) > 0.5f,
               [this, on = val (pid::fxBypass) > 0.5f] { setParam (pid::fxBypass, on ? 0.f : 1.f); });

    juce::PopupMenu skins;
    const auto names = skinNames();
    for (int i = 0; i < names.size(); ++i)
        skins.addItem (names[i], true, proc.getSkin() == i, [this, i] { applySkin (i, true); });
    m.addSubMenu ("Skin", skins);

    m.addSeparator();
    juce::PopupMenu midiMenu;
    auto* lastParam = proc.apvts.getParameter (lastTouched);
    midiMenu.addItem (lastParam != nullptr ? "MIDI Learn Last Touched (" + lastParam->getName (24) + ")" : juce::String ("MIDI Learn Last Touched"),
                      lastParam != nullptr, false, [this] { proc.beginMidiLearn (lastTouched); info ("MIDI LEARN: MOVE A CONTROLLER"); });
    midiMenu.addItem ("Clear MIDI Mappings (" + juce::String (proc.numMidiMappings()) + ")", proc.numMidiMappings() > 0, false,
                      [this] { proc.clearAllMidiMappings(); info ("ALL MIDI MAPPINGS CLEARED"); });
    midiMenu.addItem ("All Notes Off / Panic", [this] { proc.panic(); info ("PANIC: ALL NOTES OFF"); });
    m.addSubMenu ("MIDI", midiMenu);

    juce::PopupMenu session;
    session.addItem ("Init Patch (Dry)", [this] { proc.initPatch(); presetBox.setSelectedId (0, juce::dontSendNotification); info ("INIT PATCH (DRY)"); });
    session.addItem ("Copy Pattern",  [this] { patternTool (1); });
    session.addItem ("Paste Pattern", clipboardValid, false, [this] { patternTool (2); });
    session.addItem ("Reset Sequencer", [this] { proc.resetSequencer(); info ("SEQUENCER RESET"); });
    session.addItem ("Undo Pattern Edit", proc.history.canUndo(), false, [this] { undo(); });
    session.addItem ("Redo Pattern Edit", proc.history.canRedo(), false, [this] { redo(); });
    session.addSeparator();
    session.addItem ("Pattern Library...", [this] { showBrowser(); });
    session.addItem ("Import FR-777 SysEx...", [this] { importSysex(); });
    session.addSeparator();
    session.addItem ("Save User Preset...", [this] { saveUserPreset(); });
    session.addItem ("Load User Preset...", [this] { loadUserPreset(); });
    m.addSubMenu ("Session", session);

    juce::PopupMenu ab;
    ab.addItem ("A", true, proc.getABSlot() == 0, [this] { proc.selectAB (0); });
    ab.addItem ("B", true, proc.getABSlot() == 1, [this] { proc.selectAB (1); });
    ab.addItem ("Copy A -> B", [this] { proc.copyAToB(); });
    m.addSubMenu ("A/B Compare", ab);

    m.addSeparator();
    m.addItem ("About Neptune Photon 333...", [this] { showAbout(); });
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition().withDeletionCheck (*this));
}

static juce::File userPresetDir()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Neptune Photon 333").getChildFile ("User Presets");
}

void PhotonPanel::saveUserPreset()
{
    userPresetDir().createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Save User Preset", userPresetDir().getChildFile ("My Patch.photon"), "*.photon");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == juce::File()) return;
                              f = f.withFileExtension ("photon");
                              juce::MemoryBlock mb;
                              proc.getStateInformation (mb);
                              info (f.replaceWithData (mb.getData(), mb.getSize()) ? "SAVED " + f.getFileName() : juce::String ("SAVE FAILED"));
                          });
}

void PhotonPanel::loadUserPreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Load User Preset", userPresetDir(), "*.photon");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              juce::MemoryBlock mb;
                              if (f == juce::File() || ! f.loadFileAsData (mb)) return;
                              proc.snapshotPatterns();
                              // a preset changes the sound, not the view you are working in
                              const bool wasBasic = proc.isBasicMode(), wasMonitor = proc.isMonitorOn();
                              const int wasTarget = proc.getMonitorTarget();
                              const float wasScale = proc.getEditorScale();
                              proc.setStateInformation (mb.getData(), (int) mb.getSize());
                              proc.setBasicMode (wasBasic);
                              proc.setMonitorOn (wasMonitor);
                              proc.setMonitorTarget (wasTarget);
                              proc.setEditorScale (wasScale);
                              proc.clearPresetName();
                              syncFromState();
                              info ("LOADED " + f.getFileNameWithoutExtension());
                          });
}

// ---- timer / layout / paint ------------------------------------------------------------
void PhotonPanel::timerCallback()
{
    const int sel = currentPattern();
    if (sel != lastPattern)
    {
        lastPattern = sel;
        for (int i = 0; i < patternButtons.size(); ++i)
            patternButtons[i]->setToggleState (i == sel, juce::dontSendNotification);
    }

    abA.setToggleState (proc.getABSlot() == 0, juce::dontSendNotification);
    abB.setToggleState (proc.getABSlot() == 1, juce::dontSendNotification);
    undoButton->setEnabled (proc.history.canUndo());
    redoButton->setEnabled (proc.history.canRedo());

    if (fadeAlpha > 0.f)
    {
        fadeAlpha = juce::jmax (0.f, fadeAlpha - 0.12f);
        if (fadeAlpha <= 0.f) fadeSnapshot = {};
        repaint();
    }

    refreshPresetBox();
}

void PhotonPanel::resized()
{
    layoutRows();

    monitor.setBounds (extraSections[0].area.withTrimmedTop (22).reduced (4, 2));
    oled.setBounds (extraSections[1].area.withTrimmedTop (24).reduced (6, 4));

    auto edit = extraSections[2].area.withTrimmedTop (26).reduced (6, 4);
    for (int i = 0; i < 4; ++i)
        pageButtons[i]->setBounds (edit.getX() + (i % 2) * (edit.getWidth() / 2), edit.getY() + (i / 2) * 30, edit.getWidth() / 2 - 4, 28);
    for (int i = 0; i < 4; ++i)
        toolButtons[i]->setBounds (edit.getX() + (i % 2) * (edit.getWidth() / 2), edit.getY() + 62 + (i / 2) * 30, edit.getWidth() / 2 - 4, 28);

    grid.setBounds (extraSections[3].area.withTrimmedTop (24).reduced (6, 4));

    auto pats = extraSections[4].area.withTrimmedTop (20).reduced (6, 0);
    const int pw = pats.getWidth() / kNumPatterns;
    for (int i = 0; i < kNumPatterns; ++i)
        patternButtons[i]->setBounds (pats.getX() + i * pw, pats.getY(), pw - 4, pats.getHeight());

    // sequence tools: [UNDO][REDO] [<][>] [RND][scale][root][density] [BAKE] [BROWSE][IMPORT] [DRAG MIDI]
    auto tr = extraSections[5].area.withTrimmedTop (24).reduced (6, 4);
    auto place = [&tr] (juce::Component& c, int width) { c.setBounds (tr.removeFromLeft (width).reduced (2, 0)); tr.removeFromLeft (4); };
    place (*seqTools[0], 70); place (*seqTools[1], 70);
    tr.removeFromLeft (8);
    place (*seqTools[2], 84); place (*seqTools[3], 84);
    tr.removeFromLeft (8);
    place (*seqTools[4], 56);
    place (scaleBox, 130); place (rootBox, 58); place (densitySlider, 120);
    tr.removeFromLeft (8);
    place (*seqTools[5], 100);
    tr.removeFromLeft (8);
    place (*seqTools[6], 76); place (*seqTools[7], 100);
    dragPad.setBounds (tr.reduced (2, 0));

    // header
    emblem.setBounds (16, 8, 44, 44);
    basicButton.setBounds (W - 784, 12, 58, 32);
    abA.setBounds (W - 720, 12, 46, 32);
    abB.setBounds (W - 670, 12, 46, 32);
    abCopy.setBounds (W - 620, 12, 54, 32);
    presetBox.setBounds (W - 558, 14, 296, 28);
    skinBox.setBounds (W - 254, 14, 188, 28);
    menuButton.setBounds (W - 60, 10, 50, 36);

    about.setBounds (getLocalBounds());
    browser.setBounds (getLocalBounds());
}

void PhotonPanel::paintBackground (juce::Graphics& g)
{
    drawFaceplate (g);
    const auto& s = lnf.skin();
    g.setFont (panelFont (11.f, false));
    drawLegend (g, s, "PRECISION AUDIOWARE  /  STEREO BASSLINE SYNTHESIZER", { 214.f, 10.f, 470.f, 38.f },
                juce::Justification::centredLeft, s.legendDim);
    g.setFont (panelFont (34.f));
    drawLegend (g, s, "PHOTON 333", juce::Rectangle<float> (W - 290.f, H - 72.f, 270.f, 44.f), juce::Justification::centredRight, s.legend);
    g.setFont (panelFont (10.f, false));
    drawLegend (g, s, juce::String ("v") + kVersion, juce::Rectangle<float> (W - 290.f, H - 32.f, 270.f, 14.f),
                juce::Justification::centredRight, s.legendDim);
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
    : AudioProcessorEditor (p), proc (p), panel (p, lnf)
{
    setLookAndFeel (&lnf);
    addChildComponent (panel);

    panel.onScale       = [this] (float s) { setScale (s); };
    panel.onBasicMode   = [this] (bool b) { setBasicMode (b); };
    panel.onSkinChanged = [this] { if (basic != nullptr) { basic->sendLookAndFeelChange(); basic->repaint(); } };

    lastRevision = proc.getStateRevision();
    setBasicMode (proc.isBasicMode());
    startTimerHz (5);
}

PhotonEditor::~PhotonEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PhotonEditor::timerCallback()
{
    if (proc.getStateRevision() == lastRevision) return;
    lastRevision = proc.getStateRevision();
    panel.syncFromState();
    setBasicMode (proc.isBasicMode());
}

void PhotonEditor::setBasicMode (bool b)
{
    if (b && basic == nullptr)
    {
        basic = std::make_unique<BasicPanel> (proc, lnf);
        basic->onFullView  = [this] { setBasicMode (false); };
        basic->onMenu      = [this] { panel.showMainMenu(); };
        basic->onAbout     = [this] { panel.showAbout(); };
        basic->onSkin      = [this] (int i) { panel.applySkin (i, false); };
        basic->onParamMenu = [this] (const juce::String& id) { panel.showParamMenu (id); };
        addChildComponent (*basic);
    }
    proc.setBasicMode (b);
    panel.setVisible (! b);
    panel.setLive (! b);
    if (basic != nullptr) { basic->setVisible (b); basic->setLive (b); }
    setScale (proc.getEditorScale());
}

void PhotonEditor::setScale (float s)
{
    const int w = PhotonPanel::W, h = designHeight();
    s = juce::jlimit (0.5f, 1.5f, s);
    {
        // Changing the limits can resize us on the spot; that must not overwrite the saved scale.
        const juce::ScopedValueSetter<bool> guard (configuring, true);
        setResizable (true, true);
        getConstrainer()->setFixedAspectRatio (0.0);
        setResizeLimits (w / 2, h / 2, w * 3 / 2, h * 3 / 2);
        setSize (juce::roundToInt ((float) w * s), juce::roundToInt ((float) h * s));
        getConstrainer()->setFixedAspectRatio ((double) w / (double) h);
    }
    proc.setEditorScale (s);
    resized();
}

void PhotonEditor::resized()
{
    if (configuring) return;
    const float scale = (float) getWidth() / (float) PhotonPanel::W;
    proc.setEditorScale (scale);
    const auto tf = juce::AffineTransform::scale (scale);
    panel.setBounds (0, 0, PhotonPanel::W, PhotonPanel::H);
    panel.setTransform (tf);
    if (basic != nullptr)
    {
        basic->setBounds (0, 0, BasicPanel::W, BasicPanel::H);
        basic->setTransform (tf);
    }
}
