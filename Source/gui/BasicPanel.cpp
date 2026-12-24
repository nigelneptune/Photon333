#include "BasicPanel.h"
#include "Parameters.h"

using namespace Photon;

BasicPanel::BasicPanel (PhotonProcessor& p, SkinLookAndFeel& l) : PanelBase (p, l), strip (p)
{
    touch     = [] (const juce::String&) {};                // the readout under each knob shows the value
    paramMenu = [this] (const juce::String& id) { if (onParamMenu) onParamMenu (id); };

    rows.push_back ({ { "SOUND", { 20, 66, 1440, 150 } },
        { envelopeSwitch (pid::envMode, "Mode", { "303", "Blip" }), choice (pid::fltSlope, "Slope", { "3 Pole", "7 Pole" }),
          waveKnob (pid::oscAShape, "Wave"), knob (pid::oscBLevel, "Osc B Mix"),
          knob (pid::fltCutoff, "Cutoff"), knob (pid::fltRes, "Resonance"), knob (pid::fenvAmt, "Env Amount"),
          knob (pid::fenvDecay, "Decay"), knob (pid::fltAccent, "Accent"), knob (pid::glideTime, "Slide"),
          knob (pid::mainDecay, "Amp Decay"), knob (pid::ampSustain, "Sustain"), knob (pid::volume, "Level") } });

    extraSections.push_back ({ "STEPS", { 20, 224, 1440, 104 } });
    addAndMakeVisible (strip);

    rows.push_back ({ { "PLAY", { 20, 336, 560, 134 } },
        { button (pid::seqRun, "RUN"), button (pid::seqSync, "HOST SYNC"), knob (pid::seqTempo, "Tempo"),
          knob (pid::seqPattern, "Pattern"), knob (pid::seqLength, "Length"), knob (pid::seqSwing, "Swing") } });
    rows.push_back ({ { "EFFECTS", { 590, 336, 480, 134 } },
        { button (pid::distOn, "DIST"), knob (pid::distDrive, "Drive"), button (pid::chorusOn, "CHORUS"),
          button (pid::phaserOn, "PHASER"), button (pid::fxBypass, "FX BYPASS") } });
    rows.push_back ({ { "OUTPUT", { 1080, 336, 380, 134 } },
        { choice (pid::outBoost, "Boost", { "0 dB", "+6", "+12" }), button (pid::outLimiter, "LIMITER"),
          knob (pid::stereoSpread, "Spread"),
          choice (pid::osMode, "Quality", { "Eco", "HQ" }) } });

    emblem.onClick     = [this] { if (onAbout) onAbout(); };
    fullButton.onClick = [this] { if (onFullView) onFullView(); };
    menuButton.onClick = [this] { if (onMenu) onMenu(); };
    skinBox.onChange   = [this] { if (onSkin) onSkin (skinBox.getSelectedId() - 1); };
    fullButton.setTooltip ("Back to the full panel");
    menuButton.setTooltip ("Utilities: output boost, UI scale, skins, MIDI learn, panic, presets, about");
    addAndMakeVisible (emblem);
    addAndMakeVisible (fullButton);
    addAndMakeVisible (menuButton);
}

void BasicPanel::setLive (bool b)
{
    strip.setLive (b);
    if (b) startTimerHz (5); else stopTimer();
}

void BasicPanel::timerCallback()
{
    refreshPresetBox();
    if (skinBox.getSelectedId() != proc.getSkin() + 1) skinBox.setSelectedId (proc.getSkin() + 1, juce::dontSendNotification);
}

void BasicPanel::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() && onMenu) onMenu();
}

void BasicPanel::resized()
{
    layoutRows();
    strip.setBounds (extraSections[0].area.withTrimmedTop (22).reduced (6, 2));
    emblem.setBounds (16, 8, 44, 44);
    presetBox.setBounds (W - 624, 14, 296, 28);
    skinBox.setBounds (W - 320, 14, 188, 28);
    fullButton.setBounds (W - 124, 10, 58, 36);
    menuButton.setBounds (W - 60, 10, 50, 36);
}

void BasicPanel::paintBackground (juce::Graphics& g)
{
    drawFaceplate (g);
    const auto& s = lnf.skin();
    g.setFont (panelFont (26.f));
    drawLegend (g, s, "PHOTON 333", { 226.f, 10.f, 260.f, 38.f }, juce::Justification::centredLeft, s.legend);
    g.setFont (panelFont (11.f, false));
    drawLegend (g, s, juce::String ("BASIC  v") + kVersion, { 470.f, 10.f, 200.f, 38.f }, juce::Justification::centredLeft, s.legendDim);
}
