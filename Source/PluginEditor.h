#pragma once
#include "PluginProcessor.h"
#include "gui/Skins.h"
#include "gui/Widgets.h"
#include "gui/Overlays.h"

/** The front panel, laid out at a fixed design size and drawn entirely with
    vectors, so it scales crisply at any editor size. */
class PhotonPanel final : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1480, H = 1120;

    PhotonPanel (PhotonProcessor&, Photon::SkinLookAndFeel&);
    ~PhotonPanel() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void applySkin (int index, bool animate);

    std::function<void (float)> onScale;              // UI scale presets (editor resizes)

private:
    struct Section { juce::String title; juce::Rectangle<int> area; };
    void timerCallback() override;
    void touched (const juce::String& id) { lastTouched = id; oled.showParam (id); }
    void info (const juce::String& text) { oled.showMessage (text); }
    void selectPattern (int index);
    int  currentPattern() const;
    int  currentLength() const;

    // pattern operations (all undoable)
    void patternTool (int tool);                      // 0 clear, 1 copy, 2 paste, 3 rotate left
    void nudge (int by);
    void randomizePattern();
    void bakeRemix();
    void undo();
    void redo();
    void loadLibraryPattern (const Photon::LibraryPattern&);
    void importSysex();

    // menus
    void showMainMenu();
    void showParamMenu (const juce::String& paramId);
    void setParam (const char* id, float realValue);
    void saveUserPreset();
    void loadUserPreset();

    PhotonProcessor& proc;
    Photon::SkinLookAndFeel& lnf;
    Photon::TouchFn touch;
    Photon::MenuFn  paramMenu;
    juce::String lastTouched;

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

    juce::ComboBox presetBox, skinBox, scaleBox, rootBox;
    juce::Slider densitySlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> scaleAtt, rootAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> densityAtt;

    Photon::EmblemButton emblem;
    juce::TextButton abA { "A" }, abB { "B" }, abCopy { "A>B" }, menuButton { "MENU" };
    Photon::OledDisplay oled;
    Photon::StepGrid grid;
    Photon::MidiDragPad dragPad;
    juce::OwnedArray<juce::TextButton> patternButtons, pageButtons, toolButtons, seqTools;
    Photon::LedButton* remixButton = nullptr;
    juce::TextButton* undoButton = nullptr;
    juce::TextButton* redoButton = nullptr;
    Photon::PatternSteps clipboard {};
    int clipboardLength = 16;
    bool clipboardValid = false;

    Photon::AboutOverlay about;
    Photon::PatternBrowser browser;
    std::unique_ptr<juce::FileChooser> chooser;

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
    PhotonProcessor& proc;
    Photon::SkinLookAndFeel lnf;
    PhotonPanel panel;
    juce::TooltipWindow tooltips { this, 700 };
};
