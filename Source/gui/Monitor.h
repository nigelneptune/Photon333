#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Skins.h"

class PhotonProcessor;

namespace Photon
{
/** Compact waveform + envelope monitor.
    Left: the live output, triggered on a rising edge. Right: the amp envelope (bright) and
    filter envelope (dim) drawn from the current settings; drag it sideways for Main Decay,
    up/down for Amp Sustain, and use the wheel for Curve (double-click = exponential).

    POWER really switches it off: the timer stops, the audio thread stops copying samples
    and nothing is redrawn. */
class WaveMonitor final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit WaveMonitor (PhotonProcessor&);
    ~WaveMonitor() override;
    void setLive (bool panelVisible);              // hidden panels cost nothing either
    void syncFromState() { updateRunning(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::function<void (const juce::String& paramId)> onTouch;
private:
    void timerCallback() override;
    void updateRunning();
    void setParam (const char* id, float real, bool completeGesture);
    float value (const char* id) const;
    juce::Rectangle<float> wavePane() const, envPane() const;
    juce::int64 envSignature() const;
    juce::Path envelopePath (juce::Rectangle<float>, bool filter) const;

    PhotonProcessor& proc;
    juce::TextButton power { "PWR" };
    bool live = false, dragging = false, wasQuiet = false;
    float startDecay = 0.f, startSustain = 0.f;
    juce::int64 lastEnv = -1;
    std::array<float, 512> wave {};
};
}
