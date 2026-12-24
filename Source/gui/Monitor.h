#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Skins.h"

class PhotonProcessor;

namespace Photon
{
/** Compact waveform + envelope monitor.
    Left: the live output, triggered on a rising edge. Right: the amp and filter envelopes,
    drawn from the current settings. One of them is active (bright, with drag points); pick it
    from the right-click menu, its name at the top, or by grabbing its point. The active curve
    has a Decay + Sustain point; Amp also has Attack and Release points. The wheel sets Curve
    (double-click = exponential). SUS is the active envelope's Sustain.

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
    void mouseMove (const juce::MouseEvent&) override;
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

    enum class Node { None, Attack, Decay, Release };
    /** One envelope in milliseconds, on the time axis both curves share. */
    struct Shape
    {
        float attack, decay, sustain, release, curve, gate, total;
        bool sags;                                 // 303 Classic: the held VCA slowly falls
        float at (float ms) const;
    };
    Shape shape (bool filter) const;
    juce::Path envelopePath (juce::Rectangle<float>, const Shape&) const;
    juce::Point<float> nodePosition (juce::Rectangle<float>, const Shape&, Node) const;
    Node nodeAt (juce::Point<float>, bool filter) const;
    juce::Rectangle<float> curveArea() const, header() const, tab (bool filter) const;
    bool editingFilter() const;
    void setTarget (bool filter);
    void showMenu();

    PhotonProcessor& proc;
    juce::TextButton power { "PWR" };
    bool live = false, dragging = false, wasQuiet = false;
    Node dragNode = Node::None;
    float startA = 0.f, startB = 0.f, msPerPixel = 1.f, heldGate = 0.f, heldTotal = 0.f;   // time axis stands still during a drag
    std::vector<const char*> gesture;
    juce::int64 lastEnv = -1;
    std::array<float, 512> wave {};
};
}
