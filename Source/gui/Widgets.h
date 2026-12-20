#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Skins.h"
#include "seq/Sequencer.h"

class PhotonProcessor;

namespace Photon
{
using APVTS = juce::AudioProcessorValueTreeState;
using TouchFn = std::function<void (const juce::String& paramId)>;

/** Rotary knob with its legend painted underneath (hardware style). */
class Knob final : public juce::Component
{
public:
    Knob (APVTS&, const juce::String& paramId, const juce::String& legend, TouchFn onTouch);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String legend;
    std::unique_ptr<APVTS::SliderAttachment> att;
};

/** Hardware-style bat-handle toggle for 2/3-way choice parameters. */
class ChoiceSwitch final : public juce::Component
{
public:
    ChoiceSwitch (APVTS&, const juce::String& paramId, const juce::String& legend,
                  juce::StringArray optionLabels, TouchFn onTouch);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment att;
    juce::String legend; juce::StringArray labels;
    int index = 0; TouchFn touch;
};

/** Square push button with LED window, bound to a bool parameter. */
class LedButton final : public juce::TextButton
{
public:
    LedButton (APVTS&, const juce::String& paramId, const juce::String& text, TouchFn onTouch);
private:
    std::unique_ptr<APVTS::ButtonAttachment> att;
};

/** 2.4"-style OLED: live parameter readout, step position, pattern/mode info. */
class OledDisplay final : public juce::Component, private juce::Timer
{
public:
    explicit OledDisplay (PhotonProcessor&);
    void showParam (const juce::String& paramId);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    PhotonProcessor& proc;
    juce::String touchedId;
    double touchedAt = 0.0;
    int lastStep = -2;
};

/** 16-column window onto the 64-step pattern; lanes for every step property. */
class StepGrid final : public juce::Component, private juce::Timer
{
public:
    explicit StepGrid (PhotonProcessor&);
    void setPage (int p) { page = juce::jlimit (0, 3, p); repaint(); }
    int  getPage() const { return page; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    std::function<void (const juce::String&)> onInfo;
private:
    enum Lane { Gate, Note, Octave, Accent, Slide, Prob, Ratchet, NumLanes };
    void timerCallback() override;
    int  patternIndex() const;
    juce::Rectangle<float> cell (int lane, int col) const;
    bool hit (juce::Point<float>, int& lane, int& col) const;
    PhotonProcessor& proc;
    int page = 0, lastPlaying = -1;
    int dragLane = -1, dragCol = -1, dragStartValue = 0;
    float dragStartY = 0.f;
    static constexpr float labelW = 64.f;
};
} // namespace Photon
