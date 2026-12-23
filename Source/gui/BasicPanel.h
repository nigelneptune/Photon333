#pragma once
#include "PanelBase.h"
#include "gui/Overlays.h"

/** Basic Mode: a lean rack front panel with the core controls and sixteen step lights.
    It drives the same parameters as the full panel, so switching views never changes the sound. */
class BasicPanel final : public Photon::PanelBase, private juce::Timer
{
public:
    static constexpr int H = 480;

    BasicPanel (PhotonProcessor&, Photon::SkinLookAndFeel&);
    ~BasicPanel() override { stopTimer(); }
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void setLive (bool);                                    // stops every timer while hidden

    std::function<void()> onFullView, onMenu, onAbout;
    std::function<void (int)> onSkin;
    std::function<void (const juce::String& paramId)> onParamMenu;

private:
    void timerCallback() override;
    void paintBackground (juce::Graphics&) override;

    Photon::EmblemButton emblem;
    juce::TextButton fullButton { "FULL" }, menuButton { "MENU" };
    Photon::StepStrip strip;
};
