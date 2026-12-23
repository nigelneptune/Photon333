#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Skins.h"
#include "seq/Library.h"

class PhotonProcessor;

namespace Photon
{
/** Vector Neptune planet emblem, tinted from the active skin. */
void drawNeptuneEmblem (juce::Graphics&, juce::Rectangle<float> area, const Skin&);

/** Clickable emblem for the header (opens About). */
class EmblemButton final : public juce::Button
{
public:
    EmblemButton() : juce::Button ("About") { setTooltip ("About Neptune Photon 333"); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

/** Skin-aware About overlay with links and a diagnostics strip. */
class AboutOverlay final : public juce::Component, private juce::Timer
{
public:
    explicit AboutOverlay (PhotonProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void visibilityChanged() override;
private:
    void timerCallback() override { repaint(); }
    juce::Rectangle<int> card() const;
    PhotonProcessor& proc;
    juce::HyperlinkButton site, scribesim, soundcloud;
    juce::TextButton close { "CLOSE" };
};

/** Browsable library: category + tag filters, favourites, load into the current slot. */
class PatternBrowser final : public juce::Component, private juce::ListBoxModel
{
public:
    PatternBrowser (PhotonProcessor&, std::function<void (const LibraryPattern&)> onLoad);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
    void open (bool show);                                  // restores the last category, tag and pattern
    void mouseDown (const juce::MouseEvent&) override;
private:
    int getNumRows() override { return (int) filtered.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    juce::Rectangle<int> card() const;
    const LibraryPattern* selected() const;

    PhotonProcessor& proc;
    std::function<void (const LibraryPattern&)> load;
    juce::ComboBox category, tag;
    juce::ListBox list { "patterns", this };
    juce::TextButton loadBtn { "LOAD INTO SLOT" }, favBtn { "FAVOURITE" }, closeBtn { "CLOSE" };
    std::vector<const LibraryPattern*> filtered;
};
}
