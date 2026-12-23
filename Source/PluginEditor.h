#pragma once
#include "PluginProcessor.h"
#include "gui/Skins.h"
#include "gui/Widgets.h"
#include "gui/Overlays.h"
#include "gui/PanelBase.h"
#include "gui/BasicPanel.h"
#include "gui/Monitor.h"

/** The front panel, laid out at a fixed design size and drawn entirely with
    vectors, so it scales crisply at any editor size. */
class PhotonPanel final : public Photon::PanelBase, private juce::Timer
{
public:
    static constexpr int H = 1188;

    PhotonPanel (PhotonProcessor&, Photon::SkinLookAndFeel&);
    ~PhotonPanel() override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void applySkin (int index, bool animate);
    void setLive (bool);                              // stops every timer while hidden (Basic Mode)
    void syncFromState();                             // after the host restored a project
    void showMainMenu();
    void showParamMenu (const juce::String& paramId);
    void showAbout();

    std::function<void (float)> onScale;              // UI scale presets (editor resizes)
    std::function<void (bool)> onBasicMode;           // switch between full and basic view
    std::function<void()> onSkinChanged;

private:
    void timerCallback() override;
    void paintBackground (juce::Graphics&) override;
    void showBrowser();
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

    void setPage (int page);
    void saveUserPreset();
    void loadUserPreset();

    juce::String lastTouched;

    juce::ComboBox scaleBox, rootBox;
    juce::Slider densitySlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> scaleAtt, rootAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> densityAtt;

    Photon::EmblemButton emblem;
    juce::TextButton abA { "A" }, abB { "B" }, abCopy { "A>B" }, basicButton { "BASIC" }, menuButton { "MENU" };
    Photon::OledDisplay oled;
    Photon::StepGrid grid;
    Photon::WaveMonitor monitor;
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

class PhotonEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PhotonEditor (PhotonProcessor&);
    ~PhotonEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }

private:
    void timerCallback() override;                    // notices a project restored while we are open
    void setBasicMode (bool);
    void setScale (float);
    int  designHeight() const { return proc.isBasicMode() ? BasicPanel::H : PhotonPanel::H; }

    PhotonProcessor& proc;
    Photon::SkinLookAndFeel lnf;
    PhotonPanel panel;
    std::unique_ptr<BasicPanel> basic;                // built the first time it is needed
    int  lastRevision = 0;
    bool configuring = false;
    juce::TooltipWindow tooltips { this, 700 };
};
