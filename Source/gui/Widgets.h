#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Skins.h"
#include "InlineValueEditor.h"
#include "seq/Sequencer.h"

class PhotonProcessor;

namespace Photon
{
using APVTS = juce::AudioProcessorValueTreeState;
using TouchFn = std::function<void (const juce::String& paramId)>;
using MenuFn  = std::function<void (const juce::String& paramId)>;   // right-click: MIDI learn etc.

/** "Cutoff: 500 Hz" — exact value + unit for hover tooltips. */
juce::String tooltipFor (const juce::RangedAudioParameter&);

/** Rotary slider that hands right-clicks to the panel (MIDI learn) instead of dragging. */
class PanelSlider final : public juce::Slider
{
public:
    explicit PanelSlider (juce::RangedAudioParameter& p) : param (p) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override { return tooltipFor (param); }
    std::function<void()> onRightClick;
private:
    juce::RangedAudioParameter& param;
    bool rightClicked = false;
};

/** Rotary knob with its legend painted underneath (hardware style). */
class Knob final : public juce::Component
{
public:
    Knob (APVTS&, const juce::String& paramId, const juce::String& legend, TouchFn onTouch, MenuFn onMenu);
    void resized() override;
    void paint (juce::Graphics&) override;
    void lookAndFeelChanged() override;
    /** Saw icon on the left, square icon on the right (for the saw-to-square morph knobs). */
    void showWaveIcons()                     { waveIcons = true; resized(); repaint(); }
    PanelSlider slider;
    Neptune::InlineValueEditor readout;      // double-click to type an exact value
private:
    bool waveIcons = false;
    juce::String legend;
    std::unique_ptr<APVTS::SliderAttachment> att;
};

/** Momentary performance button (held = on), e.g. Manual Accent / Manual Slide. */
class MomentaryButton final : public juce::TextButton
{
public:
    MomentaryButton (APVTS&, const juce::String& paramId, const juce::String& text, TouchFn onTouch, MenuFn onMenu);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override { return tooltipFor (param) + "  (hold)"; }
private:
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment att;
    TouchFn touch; MenuFn menu;
};

/** Slide switch for 2/3-way choice parameters. The cap runs in its own slot on the left and
    every option is printed beside its position, so the cap can never cover a label.
    Click an option to select it, or the slot to step through them. */
class ChoiceSwitch final : public juce::Component, public juce::TooltipClient
{
public:
    ChoiceSwitch (APVTS&, const juce::String& paramId, const juce::String& legend,
                  juce::StringArray optionLabels, TouchFn onTouch, MenuFn onMenu);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::String getTooltip() override { return tooltipFor (param); }
    std::function<void()> beforeUserChange, afterUserChange;
private:
    juce::Rectangle<float> slot() const;                    // the cap's track
    juce::Rectangle<float> row (int option) const;          // full-width strip for one option
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment att;
    juce::String legend; juce::StringArray labels;
    int index = 0; TouchFn touch; MenuFn menu;
};

/** Square push button with LED window, bound to a bool parameter. */
class LedButton final : public juce::TextButton
{
public:
    LedButton (APVTS&, const juce::String& paramId, const juce::String& text, TouchFn onTouch, MenuFn onMenu);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override { return tooltipFor (param); }
private:
    juce::RangedAudioParameter& param;
    std::unique_ptr<APVTS::ButtonAttachment> att;
    MenuFn menu; bool rightClicked = false, pressed = false;
};

/** Plain action button (no parameter) with a tooltip. */
class ActionButton final : public juce::TextButton
{
public:
    ActionButton (const juce::String& text, const juce::String& tip, std::function<void()> action)
        : juce::TextButton (text) { setTooltip (tip); onClick = std::move (action); }
};

/** 2.4"-style OLED: live parameter readout, step position, pattern/mode info. */
class OledDisplay final : public juce::Component, private juce::Timer
{
public:
    explicit OledDisplay (PhotonProcessor&);
    void showParam (const juce::String& paramId);
    void showMessage (const juce::String& text);
    void setLive (bool b) { if (b) startTimerHz (20); else stopTimer(); }   // no timer while hidden
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    PhotonProcessor& proc;
    juce::String touchedId, message;
    double touchedAt = 0.0, messageAt = 0.0;
    juce::int64 signature() const;                          // changes only when the display would
    juce::int64 lastSignature = -1;
};

/** 16-column window onto the 64-step pattern; lanes for every step property.
    Drag across the GATE lane to tie a note over several steps; drag across ACCENT, SLIDE
    or TIE to paint or erase them. */
class StepGrid final : public juce::Component, private juce::Timer
{
public:
    explicit StepGrid (PhotonProcessor&);
    void setPage (int p) { page = juce::jlimit (0, 3, p); repaint(); }
    void setLive (bool b) { if (b) startTimerHz (20); else stopTimer(); }   // no timer while hidden
    int  getPage() const { return page; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void (const juce::String&)> onInfo;
private:
    enum Lane { Gate, Note, Octave, Accent, Slide, Tie, Prob, Ratchet, NumLanes };
    void timerCallback() override;
    int  patternIndex() const;
    juce::Rectangle<float> cell (int lane, int col) const;
    bool hit (juce::Point<float>, int& lane, int& col) const;
    int  colAt (float x) const;
    void paintSteps (int from, int to);                     // applies paintValue to dragLane over a range
    juce::int64 signature() const;
    PhotonProcessor& proc;
    juce::int64 lastSignature = -1;
    int  page = 0, lastPaintCol = -1;
    bool paintValue = false;
    int dragLane = -1, dragCol = -1, dragStartValue = 0, tieEnd = -1;
    float dragStartY = 0.f;
    PatternSteps dragOrig {};
    static constexpr float labelW = 64.f;
};

/** Sixteen clean step lights for Basic Mode: click to switch a step on or off. Follows the
    playing page and repaints only when something changes. */
class StepStrip final : public juce::Component, private juce::Timer
{
public:
    explicit StepStrip (PhotonProcessor&);
    void setLive (bool b) { if (b) startTimerHz (20); else stopTimer(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    int  patternIndex() const;
    juce::int64 signature() const;
    PhotonProcessor& proc;
    int page = 0;
    juce::int64 lastSignature = -1;
};

/** Drag this onto a DAW track to drop the current pattern as a MIDI clip. */
class MidiDragPad final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit MidiDragPad (PhotonProcessor& p);
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }
    std::function<void (const juce::String&)> onInfo;
private:
    juce::File writeClip() const;
    PhotonProcessor& proc;
    bool dragging = false;
};
} // namespace Photon
