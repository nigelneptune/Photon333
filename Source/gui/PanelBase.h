#pragma once
#include "PluginProcessor.h"
#include "gui/Skins.h"
#include "gui/Widgets.h"

namespace Photon
{
/** What the full panel and Basic Mode share: titled rows of controls, the preset and skin
    menus, and a faceplate that is rendered once and then reused as an image, so a moving
    playhead never redraws thousands of brushed-metal lines. */
class PanelBase : public juce::Component
{
public:
    static constexpr int W = 1480;

    PanelBase (PhotonProcessor&, SkinLookAndFeel&);
    void paint (juce::Graphics&) override;
    void lookAndFeelChanged() override { background = {}; }

protected:
    struct Section { juce::String title; juce::Rectangle<int> area; };

    virtual void paintBackground (juce::Graphics&) = 0;
    void drawFaceplate (juce::Graphics&);
    void drawSection (juce::Graphics&, const Section&);
    void layoutRows();
    void refreshPresetBox();                                // follows preset changes made elsewhere
    void setParam (const char* id, float realValue);

    template <typename T, typename... Args> T* make (Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto* raw = c.get();
        addAndMakeVisible (*raw);
        owned.push_back (std::move (c));
        return raw;
    }
    Knob* knob (const char* id, const char* legend)                                 { return make<Knob> (proc.apvts, id, legend, touch, paramMenu); }
    Knob* waveKnob (const char* id, const char* legend)                             { auto* k = knob (id, legend); k->showWaveIcons(); return k; }
    ChoiceSwitch* choice (const char* id, const char* legend, juce::StringArray o)  { return make<ChoiceSwitch> (proc.apvts, id, legend, o, touch, paramMenu); }
    LedButton* button (const char* id, const char* text)                            { return make<LedButton> (proc.apvts, id, text, touch, paramMenu); }
    /** A switch that changes the envelope type. Sustain follows it, unless the player has set
        Sustain by hand: a Blip should blip and a Gate should hold. */
    ChoiceSwitch* envelopeSwitch (const char* id, const char* legend, juce::StringArray o);

    PhotonProcessor& proc;
    SkinLookAndFeel& lnf;
    TouchFn touch;
    MenuFn  paramMenu;
    std::vector<std::pair<Section, std::vector<juce::Component*>>> rows;
    std::vector<Section> extraSections;
    juce::ComboBox presetBox, skinBox;

private:
    float neutralSustainNow() const;
    std::vector<std::unique_ptr<juce::Component>> owned;
    juce::Image background;
    bool sustainFollows = false;
};
}
