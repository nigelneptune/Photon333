#pragma once
#include "PluginProcessor.h"
#include "gui/Skins.h"
#include "gui/Widgets.h"

/** The front panel, laid out at a fixed design size and drawn entirely with
    vectors, so it scales crisply at any editor size. */
class PhotonPanel final : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1480, H = 900;

    PhotonPanel (PhotonProcessor&, Photon::SkinLookAndFeel&);
    ~PhotonPanel() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void applySkin (int index, bool animate);

private:
    struct Section { juce::String title; juce::Rectangle<int> area; };
    void timerCallback() override;
    void touched (const juce::String& id) { oled.showParam (id); }
    void selectPattern (int index);
    void patternTool (int tool);

    PhotonProcessor& proc;
    Photon::SkinLookAndFeel& lnf;
    Photon::TouchFn touch;

    std::vector<std::unique_ptr<juce::Component>> owned;
    template <typename T, typename... Args> T* make (Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto* raw = c.get();
        addAndMakeVisible (*raw);
        owned.push_back (std::move (c));
        return raw;
    }

    std::vector<std::pair<Section, std::vector<juce::Component*>>> rows;
    std::vector<Section> extraSections;

    juce::ComboBox presetBox, skinBox;
    Photon::OledDisplay oled;
    Photon::StepGrid grid;
    juce::OwnedArray<juce::TextButton> patternButtons, pageButtons, toolButtons;
    Photon::LedButton* remixButton = nullptr;
    std::array<Photon::Step, Photon::kMaxSteps> clipboard {};
    bool clipboardValid = false;

    juce::Image fadeSnapshot;
    float fadeAlpha = 0.f;
    int  lastPattern = -1;
};

class PhotonEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PhotonEditor (PhotonProcessor&);
    ~PhotonEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }

private:
    Photon::SkinLookAndFeel lnf;
    PhotonPanel panel;
};
