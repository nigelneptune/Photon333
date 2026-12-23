#include "PanelBase.h"
#include "Parameters.h"
#include "Presets.h"

namespace Photon
{
PanelBase::PanelBase (PhotonProcessor& p, SkinLookAndFeel& l) : proc (p), lnf (l)
{
    for (int i = 0; i < proc.numPresets(); ++i) presetBox.addItem (proc.presetName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("INIT / USER");
    presetBox.setSelectedId (proc.currentPreset() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) proc.loadPreset (presetBox.getSelectedId() - 1); };
    presetBox.setTooltip ("Factory presets (read-only). Use MENU > Session > Save User Preset to keep your own.");
    addAndMakeVisible (presetBox);

    skinBox.addItemList (skinNames(), 1);
    skinBox.setSelectedId (proc.getSkin() + 1, juce::dontSendNotification);
    addAndMakeVisible (skinBox);
}

void PanelBase::refreshPresetBox()
{
    const int id = proc.currentPreset() + 1;
    if (presetBox.getSelectedId() != id) presetBox.setSelectedId (id, juce::dontSendNotification);
}

void PanelBase::setParam (const char* id, float realValue)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }
}

float PanelBase::neutralSustainNow() const
{
    return neutralSustain (juce::roundToInt (proc.apvts.getRawParameterValue (pid::envMode)->load()),
                           juce::roundToInt (proc.apvts.getRawParameterValue (pid::ampShape)->load()));
}

ChoiceSwitch* PanelBase::envelopeSwitch (const char* id, const char* legend, juce::StringArray o)
{
    auto* sw = choice (id, legend, o);
    sw->beforeUserChange = [this]
    {
        sustainFollows = std::abs (proc.apvts.getRawParameterValue (pid::ampSustain)->load() - neutralSustainNow()) < 0.005f;
    };
    sw->afterUserChange = [this] { if (sustainFollows) setParam (pid::ampSustain, neutralSustainNow()); };
    return sw;
}

void PanelBase::layoutRows()
{
    for (auto& [sec, comps] : rows)
    {
        auto area = sec.area.withTrimmedTop (24).reduced (6, 2);
        const int n = (int) comps.size();
        const int w = area.getWidth() / juce::jmax (1, n);
        for (int i = 0; i < n; ++i)
        {
            auto cell = juce::Rectangle<int> (area.getX() + i * w, area.getY(), w, area.getHeight());
            if (dynamic_cast<juce::TextButton*> (comps[(size_t) i]) != nullptr)
                comps[(size_t) i]->setBounds (cell.withSizeKeepingCentre (juce::jmin (w - 6, 74), 46).translated (0, -6));
            else
                comps[(size_t) i]->setBounds (cell.withSizeKeepingCentre (juce::jmin (w, 88), juce::jmin (area.getHeight(), 122)));
        }
    }
}

void PanelBase::paint (juce::Graphics& g)
{
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    const int w = juce::jlimit (1, 6000, juce::roundToInt ((float) getWidth() * scale));
    const int h = juce::jlimit (1, 6000, juce::roundToInt ((float) getHeight() * scale));
    if (background.isNull() || background.getWidth() != w || background.getHeight() != h)
    {
        background = juce::Image (juce::Image::RGB, w, h, true);
        juce::Graphics bg (background);
        bg.addTransform (juce::AffineTransform::scale ((float) w / (float) getWidth(), (float) h / (float) getHeight()));
        paintBackground (bg);
    }
    g.drawImage (background, getLocalBounds().toFloat());
}

void PanelBase::drawFaceplate (juce::Graphics& g)
{
    const auto& s = lnf.skin();
    auto r = getLocalBounds().toFloat();

    g.setGradientFill (juce::ColourGradient (s.panelTop, 0.f, 0.f, s.panelBottom, 0.f, r.getBottom(), false));
    g.fillRect (r);

    if (s.brushed)
    {
        juce::Random rng (1997);
        for (int i = 0; i < s.grainLines; ++i)
        {
            const float y = rng.nextFloat() * r.getHeight();
            g.setColour (s.brushStreak.withMultipliedAlpha (0.4f + rng.nextFloat()));
            g.drawHorizontalLine ((int) y, rng.nextFloat() * r.getWidth() * 0.5f, r.getWidth() * (0.5f + rng.nextFloat() * 0.5f));
        }
        if (s.machined)   // anodised micro-grain: a second, darker set of hairlines
            for (int i = 0; i < s.grainLines / 2; ++i)
            {
                const float y = rng.nextFloat() * r.getHeight();
                g.setColour (juce::Colours::black.withAlpha (0.035f + 0.04f * rng.nextFloat()));
                g.drawHorizontalLine ((int) y, rng.nextFloat() * r.getWidth() * 0.3f, r.getWidth() * (0.4f + rng.nextFloat() * 0.6f));
            }
    }

    if (s.screws)
    {
        // faceplate bevel + four rack screws
        const float fw = r.getWidth(), fh = r.getHeight();
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawRect (r.reduced (1.f), 1.f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawRect (r, 1.f);
        using P = juce::Point<float>;
        for (auto pt : std::initializer_list<P> { P (10.f, 10.f), P (fw - 10.f, 10.f), P (10.f, fh - 10.f), P (fw - 10.f, fh - 10.f) })
        {
            auto head = juce::Rectangle<float> (11.f, 11.f).withCentre (pt);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe8ecf0), head.getX(), head.getY(),
                                                     juce::Colour (0xff5c646e), head.getRight(), head.getBottom(), false));
            g.fillEllipse (head);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawEllipse (head, 0.8f);
            g.drawLine (pt.x - 3.5f, pt.y + 1.f, pt.x + 3.5f, pt.y - 1.f, 1.4f);   // slot
        }
    }

    // brand
    g.setFont (panelFont (26.f));
    drawLegend (g, s, "NEPTUNE", { 68.f, 10.f, 170.f, 38.f }, juce::Justification::centredLeft, s.legend);

    for (auto& row : rows) drawSection (g, row.first);
    for (auto& sec : extraSections) drawSection (g, sec);
}

void PanelBase::drawSection (juce::Graphics& g, const Section& sec)
{
    const auto& s = lnf.skin();
    auto area = sec.area;
    auto bar = area.removeFromTop (18).toFloat();
    g.setColour (s.sectionBar);
    g.fillRect (bar.withHeight (2.f));
    auto label = bar.withSizeKeepingCentre (juce::jmin (bar.getWidth() - 8.f, (float) sec.title.length() * 9.f + 26.f), 16.f);
    g.fillRect (label);
    g.setColour (s.sectionText);
    g.setFont (panelFont (11.f));
    g.drawFittedText (sec.title, label.toNearestInt(), juce::Justification::centred, 1, 0.7f);
}
}
