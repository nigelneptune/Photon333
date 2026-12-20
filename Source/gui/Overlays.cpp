#include "Overlays.h"
#include "PluginProcessor.h"
#include "Parameters.h"

namespace Photon
{
static const Skin& skinOf (juce::Component& c)
{
    if (auto* lf = dynamic_cast<SkinLookAndFeel*> (&c.getLookAndFeel())) return lf->skin();
    return getSkin (0);
}

// ====================================================================== emblem
void drawNeptuneEmblem (juce::Graphics& g, juce::Rectangle<float> area, const Skin& s)
{
    const float d = juce::jmin (area.getWidth(), area.getHeight());
    auto planet = area.withSizeKeepingCentre (d * 0.62f, d * 0.62f);
    const auto c = planet.getCentre();
    const auto tint = s.knobArc;

    // back half of the ring
    juce::Path ring;
    ring.addEllipse (juce::Rectangle<float> (d * 0.98f, d * 0.26f).withCentre (c));
    const auto ringTf = juce::AffineTransform::rotation (-0.35f, c.x, c.y);
    g.setColour (tint.withAlpha (0.45f));
    g.strokePath (ring, juce::PathStrokeType (d * 0.035f), ringTf);

    // planet body: deep-to-bright radial gradient + atmospheric bands
    juce::ColourGradient body (tint.brighter (0.6f), c.x - d * 0.12f, c.y - d * 0.14f,
                               tint.darker (1.4f), c.x + d * 0.3f, c.y + d * 0.3f, true);
    g.setGradientFill (body);
    g.fillEllipse (planet);

    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addEllipse (planet);
        g.reduceClipRegion (clip);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        for (int i = 0; i < 5; ++i)
        {
            const float y = planet.getY() + planet.getHeight() * (0.2f + 0.15f * (float) i);
            g.fillRect (juce::Rectangle<float> (planet.getX(), y, planet.getWidth(), d * 0.022f * (1.f + (float) (i % 2))));
        }
        // the Great Dark Spot
        g.setColour (tint.darker (2.0f).withAlpha (0.55f));
        g.fillEllipse (juce::Rectangle<float> (d * 0.14f, d * 0.08f).withCentre ({ c.x + d * 0.08f, c.y + d * 0.05f }));
    }

    // front half of the ring (lower arc) over the planet
    juce::Path front;
    front.addCentredArc (c.x, c.y, d * 0.49f, d * 0.13f, 0.f,
                         juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi + juce::MathConstants<float>::pi, true);
    g.setColour (tint.withAlpha (0.9f));
    g.strokePath (front, juce::PathStrokeType (d * 0.04f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), ringTf);
}

void EmblemButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto s = skinOf (*this);
    auto r = getLocalBounds().toFloat();
    if (over || down) { g.setColour (s.legend.withAlpha (down ? 0.25f : 0.12f)); g.fillEllipse (r); }
    drawNeptuneEmblem (g, r.reduced (1.f), s);
}

// ====================================================================== About
AboutOverlay::AboutOverlay (PhotonProcessor& p)
    : proc (p),
      site ("www.splitstems.com", juce::URL ("https://www.splitstems.com")),
      soundcloud ("soundcloud.com/nigelneptune", juce::URL ("https://soundcloud.com/nigelneptune"))
{
    for (auto* l : { &site, &soundcloud })
    {
        l->setFont (panelFont (15.f), false, juce::Justification::centred);
        addAndMakeVisible (*l);
    }
    close.onClick = [this] { setVisible (false); };
    addAndMakeVisible (close);
    startTimerHz (4);
}

juce::Rectangle<int> AboutOverlay::card() const
{
    return getLocalBounds().withSizeKeepingCentre (640, 560);
}

void AboutOverlay::mouseDown (const juce::MouseEvent& e)
{
    if (! card().contains (e.getPosition())) setVisible (false);
}

void AboutOverlay::resized()
{
    auto c = card();
    site.setBounds (c.getX() + 40, c.getY() + 330, c.getWidth() - 80, 26);
    soundcloud.setBounds (c.getX() + 40, c.getY() + 358, c.getWidth() - 80, 26);
    close.setBounds (c.getCentreX() - 60, c.getBottom() - 52, 120, 36);
}

void AboutOverlay::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    for (auto* l : { &site, &soundcloud }) l->setColour (juce::HyperlinkButton::textColourId, s.oledText);

    g.fillAll (juce::Colours::black.withAlpha (0.55f));
    auto c = card().toFloat();
    g.setGradientFill (juce::ColourGradient (s.panelTop, c.getX(), c.getY(), s.panelBottom, c.getX(), c.getBottom(), false));
    g.fillRoundedRectangle (c, 12.f);
    g.setColour (s.sectionBar.withAlpha (0.6f));
    g.drawRoundedRectangle (c, 12.f, 2.f);

    drawNeptuneEmblem (g, juce::Rectangle<float> (c.getCentreX() - 75.f, c.getY() + 18.f, 150.f, 150.f), s);

    auto text = c.reduced (36.f, 0.f).withTrimmedTop (176.f);
    g.setColour (s.legend);
    g.setFont (panelFont (30.f));
    g.drawText ("NEPTUNE PHOTON 333", text.removeFromTop (36.f), juce::Justification::centred);
    g.setFont (panelFont (14.f, false));
    g.setColour (s.legendDim);
    g.drawText ("Neptune Precision AudioWare  -  Planet Neptune Enterprises", text.removeFromTop (22.f), juce::Justification::centred);
    g.drawText (juce::String ("Version v") + kVersion + "   |   " + JucePlugin_Manufacturer, text.removeFromTop (22.f), juce::Justification::centred);
    g.setColour (s.legend);
    g.setFont (panelFont (13.f, false));
    g.drawFittedText ("A clean-room, studio-grade monophonic acid bassline instrument: dual PolyBLEP VCOs,\n"
                      "switchable 3-pole / 7-pole ZDF filter, accent capacitor and a 64-step sequencer.",
                      text.removeFromTop (44.f).toNearestInt(), juce::Justification::centred, 2);

    // links occupy y+330..y+384 (child buttons)
    auto safety = c.reduced (36.f, 0.f).withTrimmedTop (392.f).removeFromTop (26.f);
    g.setColour (s.ledOn);
    g.setFont (panelFont (12.5f));
    g.drawText ("Safety: start at 0 dB Output Boost and raise it only after checking your monitor level.",
                safety, juce::Justification::centred);

    // diagnostics strip
    auto diag = c.reduced (24.f, 0.f).withTrimmedTop (426.f).removeFromTop (60.f);
    g.setColour (s.oledBg);
    g.fillRoundedRectangle (diag, 6.f);
    g.setColour (s.oledText);
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.5f, juce::Font::plain)));
    juce::String l1, l2;
    l1 << "SR " << juce::String (proc.getPreparedRate() / 1000.0, 1) << " kHz   BUFFER " << proc.getPreparedBlock()
       << " (last " << proc.getLastBlock() << ")   OS " << proc.getOsFactor() << "x   LATENCY " << proc.getLatencySamples() << " smp";
    l2 << "SKIN " << s.name.toUpperCase() << "   BUILD v" << kVersion << " (" << __DATE__ << ")   MIDI CC MAPS "
       << proc.numMidiMappings() << "   " << (juce::PluginHostType().getHostDescription());
    auto d2 = diag.reduced (12.f, 6.f);
    g.drawText (l1, d2.removeFromTop (d2.getHeight() / 2), juce::Justification::centredLeft);
    g.drawText (l2, d2, juce::Justification::centredLeft);
}

// ============================================================== PatternBrowser
PatternBrowser::PatternBrowser (PhotonProcessor& p, std::function<void (const LibraryPattern&)> onLoad)
    : proc (p), load (std::move (onLoad))
{
    category.addItemList (proc.library.categories(), 1);
    category.setSelectedId (1, juce::dontSendNotification);
    category.onChange = [this] { refresh(); };
    addAndMakeVisible (category);

    tag.onChange = [this] { refresh(); };
    addAndMakeVisible (tag);

    list.setRowHeight (24);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (list);

    loadBtn.onClick = [this] { if (auto* lp = selected()) load (*lp); };
    favBtn.onClick = [this]
    {
        if (auto* lp = selected()) { proc.library.toggleFavourite (lp->key()); list.repaint(); }
    };
    closeBtn.onClick = [this] { setVisible (false); };
    for (auto* b : { &loadBtn, &favBtn, &closeBtn }) addAndMakeVisible (*b);
    refresh();
}

juce::Rectangle<int> PatternBrowser::card() const { return getLocalBounds().withSizeKeepingCentre (720, 640); }

void PatternBrowser::mouseDown (const juce::MouseEvent& e)
{
    if (! card().contains (e.getPosition())) setVisible (false);
}

void PatternBrowser::refresh()
{
    // rebuild tag list (keeps the selection by text)
    const auto keepTag = tag.getText();
    tag.clear (juce::dontSendNotification);
    tag.addItemList (proc.library.allTags(), 1);
    const int tagIdx = proc.library.allTags().indexOf (keepTag);
    tag.setSelectedItemIndex (juce::jmax (0, tagIdx), juce::dontSendNotification);

    const auto cat = category.getText();
    const auto t = tag.getSelectedItemIndex() > 0 ? tag.getText() : juce::String();
    filtered.clear();
    for (auto& lp : proc.library.all())
    {
        if (cat == "Favourites" && ! proc.library.isFavourite (lp.key())) continue;
        if (cat != "All" && cat != "Favourites" && lp.category != cat) continue;
        if (t.isNotEmpty() && ! lp.tags.contains (t)) continue;
        filtered.push_back (&lp);
    }
    list.updateContent();
    list.repaint();
}

const LibraryPattern* PatternBrowser::selected() const
{
    const int r = list.getSelectedRow();
    return juce::isPositiveAndBelow (r, (int) filtered.size()) ? filtered[(size_t) r] : nullptr;
}

void PatternBrowser::resized()
{
    auto c = card().reduced (20);
    c.removeFromTop (44);
    auto top = c.removeFromTop (30);
    category.setBounds (top.removeFromLeft (220));
    top.removeFromLeft (12);
    tag.setBounds (top.removeFromLeft (220));
    c.removeFromTop (10);
    auto bottom = c.removeFromBottom (40);
    closeBtn.setBounds (bottom.removeFromRight (120));
    bottom.removeFromRight (10);
    favBtn.setBounds (bottom.removeFromRight (140));
    bottom.removeFromRight (10);
    loadBtn.setBounds (bottom.removeFromRight (180));
    c.removeFromBottom (10);
    list.setBounds (c);
}

void PatternBrowser::paint (juce::Graphics& g)
{
    const auto& s = skinOf (*this);
    g.fillAll (juce::Colours::black.withAlpha (0.55f));
    auto c = card().toFloat();
    g.setGradientFill (juce::ColourGradient (s.panelTop, c.getX(), c.getY(), s.panelBottom, c.getX(), c.getBottom(), false));
    g.fillRoundedRectangle (c, 12.f);
    g.setColour (s.sectionBar.withAlpha (0.6f));
    g.drawRoundedRectangle (c, 12.f, 2.f);

    auto head = c.reduced (20.f).removeFromTop (40.f);
    g.setColour (s.legend);
    g.setFont (panelFont (20.f));
    g.drawText ("PATTERN LIBRARY", head, juce::Justification::centredLeft);
    g.setFont (panelFont (12.f, false));
    g.setColour (s.legendDim);
    g.drawText (juce::String ((int) filtered.size()) + " patterns  -  read-only, loads copy into the current slot",
                head, juce::Justification::centredRight);

    g.setColour (s.gridBg);
    g.fillRoundedRectangle (list.getBounds().toFloat().expanded (4.f), 6.f);
}

void PatternBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel)
{
    if (! juce::isPositiveAndBelow (row, (int) filtered.size())) return;
    const auto& s = skinOf (*this);
    const auto& lp = *filtered[(size_t) row];
    if (sel) { g.setColour (s.gridPlayhead); g.fillRect (0, 0, w, h); }

    const bool fav = proc.library.isFavourite (lp.key());
    g.setColour (fav ? s.gridAccent : s.gridLine);
    g.setFont (panelFont (14.f));
    g.drawText (fav ? "*" : "-", 6, 0, 16, h, juce::Justification::centred);

    g.setColour (s.gridOn);
    g.setFont (panelFont (13.f));
    g.drawText (lp.name, 28, 0, w / 2, h, juce::Justification::centredLeft);
    g.setColour (s.legendDim);
    g.setFont (panelFont (11.f, false));
    g.drawText (lp.category + "  |  " + lp.tags.joinIntoString (", ") + "  |  " + juce::String (lp.length) + " st",
                w / 2, 0, w / 2 - 8, h, juce::Justification::centredRight);
}

void PatternBrowser::listBoxItemClicked (int, const juce::MouseEvent&) {}
void PatternBrowser::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    if (juce::isPositiveAndBelow (row, (int) filtered.size())) load (*filtered[(size_t) row]);
}
}
