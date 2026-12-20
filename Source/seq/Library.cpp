#include "Library.h"
#include "Syx777.h"

namespace Photon
{
namespace
{
struct Def { const char* name; const char* tags; const char* text; };

// 32 original Neptune factory patterns (clean-room; written for this instrument).
const Def kFactory[] =
{
    { "Rain Drop Classic",   "acid,classic,16th",     "A1 A1a A2s E2 A1 G1a A1s A2 C2a A1 D#2s E2 A1 ~ G2as A1" },
    { "Squelch Walk",        "acid,rolling,16th",     "C2 C2a C3 C2 D#2s F2 C2a C2 G2s G#2 C2 C3a C2 A#1s C2 C2a" },
    { "Octave Pump",         "techno,octave,simple",  "C2a C3 C2 C3 C2a C3 C2 C3s C2a C3 C2 C3 C2a C3 C2s C3" },
    { "Minimal Root",        "minimal,techno,sparse", "C2a - - C2 - - C2 - C2a - - C2 - C2s C3 -" },
    { "Phrygian Prowl",      "acid,dark,phrygian",    "E1a F1 E1 - G1s E1 F1a E1 - E2 E1 D2s C2 E1a ~ F1" },
    { "Detroit Stride",      "techno,groove,16th",    "G1a G1 A#1 G1 C2s G1 G1a F1 G1 G1 D2s C2 G1a A#1 G1 F1s" },
    { "Bubble Line",         "acid,bouncy,major",     "C2 E2s G2 C3 - G2 E2a C2 - C2 D2s E2 G2a ~ E2 D2" },
    { "Ratchet Rattle",      "ratchet,techno,fx",     "F1a F1 F2s F1 F1r2 G#1 F1a C2s F1 F1 F1r3 D#2a F1 F2 F1s G1" },
    { "Slide Ladder",        "slide,acid,melodic",    "C2s D2s D#2s F2s G2s G#2s A#2s C3a - C3s A#2s G#2s G2s F2s D#2s D2" },
    { "Warehouse 4x4",       "house,warehouse",       "A1a - A1 A2 A1a - A1 A2s A1a - A1 A2 A1a C2 A1 G1s" },
    { "Hollow Tom",          "minimal,percussive",    "D1a - D2 - D1 - D2a - D1 D1 - D2 D1a - D2 -" },
    { "Swamp Crawl",         "slow,dark,tie",         "C1a ~ ~ D#1s F1 ~ - C1 C1a ~ G1s F1 D#1 ~ - -" },
    { "Mixolydian Funk",     "funk,groove,major",     "G1a - G1 A#1 C2s - G1 F1 G1a G2 - F2s D2 C2 A#1 G1" },
    { "Third Rail",          "acid,driving,16th",     "B1a B1 B1 D2s B1 B1a E2 B1 B1 F#2s B1 B1a A2 B1 D2s B1" },
    { "Laser Grid",          "fm,techno,staccato",    "C2a - C2 C3 - C2a A#1 - C2a - D#2 C2 - G1a C2 C2r2" },
    { "Dub Pressure",        "dub,sparse,tie",        "G1a ~ ~ - - - G1 ~ D2s C2 ~ - A#1 ~ - -" },
    { "Acid Rain II",        "acid,classic,variation","A1a A1 A2s A1 E2 A1a G1 A1s C2 A1 E2a D2 A1s G2 A1 A1a" },
    { "Hypno Loop",          "trance,hypnotic",       "E1a E2 E1 B1 E1s E2 E1a D2 E1 E2 E1s B1 E1a E2 G2s E2" },
    { "Broken Beat",         "breaks,syncopated",     "C2a - - C2 - C2s D#2 - C2a - G1 - C2s C2 - A#1" },
    { "Glide Pillar",        "slide,lead,tie",        "E2s G2s A2 ~ C3s B2s A2 - E2s G2s A2 ~ D3as C3s B2 G2" },
    { "Stab & Tail",         "stab,dynamic,tie",      "D2a ~ ~ - D2 D2 - D3 D2a ~ - D2 F2 - D2 C2" },
    { "Sub Anchor",          "sub,7-pole,deep",       "E1a ~ - E1 - - E1s G1 E1a ~ - D1 - E1 ~ -" },
    { "Screamer Run",        "lead,sync,melodic",     "A2a C3s D3 E3 - A2 G3as E3 D3 C3a ~ A2 - E3s G3 A3a" },
    { "Zap Machine",         "percussive,fx",         "C2a - C2 - C2a C2 - C2 C2a - C2r3 - C2a - C3 C2" },
    { "Minor Pentatonic",    "melodic,pentatonic",    "A1a C2 D2 E2s G2 E2 D2a C2 A1 C2s D2 E2 G2a A2 G2s E2" },
    { "Probability Pulse",   "generative,probability","C2a C2p60 C3p40 C2 C2p70 D#2sp50 C2a C2p60 G2p30 C2 C2a C3p50 C2p70 A#1s C2p60 C2" },
    { "Triplet Feel",        "triplet,swing",         "C2a - C2 C3 - C2 C2a - C2 G2s - C2" },
    { "Long Throw",          "32 step,evolving",      "C2a C2 C3 C2 D#2s F2 C2 C2 G2a C2 A#1s C2 C2 C3 C2 G1s "
                                                      "C2a C2 C3 C2 D#2 F2s G2 G#2a G2 F2s D#2 C2 A#1 C2a ~ ~" },
    { "Neptune Orbit",       "neptune,melodic,signature", "D2a F2 A2s D3 C3 A2 F2a D2 E2s F2 A2 C3a A#2s A2 F2 E2" },
    { "Ice Moon",            "neptune,sparse,tie",    "F#1a ~ C#2 - F#1 ~ E2s F#2 - F#1a ~ A1 - C#2s B1 A1" },
    { "Trojan Gate",         "neptune,driving",       "C2a C2 G1 C2 C2s D#2 C2a C2 A#1 C2 C2s F2 C2a C2 G2s F2" },
    { "Deep Blue Ritual",    "neptune,dark,7-pole",   "A0a ~ - A0 - - A0s A1 A0a - A0 - C1a - A0 G0" },
};
}

PatternLibrary::PatternLibrary()
{
    for (auto& d : kFactory)
    {
        LibraryPattern lp;
        lp.name = d.name; lp.category = "Factory";
        lp.tags = juce::StringArray::fromTokens (d.tags, ",", "");
        lp.length = juce::jlimit (1, kMaxSteps, parsePatternText (d.text, lp.steps));
        items.push_back (std::move (lp));
    }

    const auto* bank = syx777::builtInBank();
    for (int p = 0; p < syx777::kBuiltInPatterns; ++p)
    {
        const auto* pat = bank + p * syx777::kPatternBytes;
        if (! syx777::hasNotes (pat)) continue;
        LibraryPattern lp;
        lp.name = "777 Bank " + juce::String (p / 16 + 1).paddedLeft ('0', 2) + " - Pattern " + juce::String (p % 16 + 1).paddedLeft ('0', 2);
        lp.category = "777 Patterns";
        lp.tags = { "777", "bank " + juce::String (p / 16 + 1) };
        lp.length = fromLegacy777 (pat, lp.steps);
        items.push_back (std::move (lp));
    }

    loadFavourites();
}

juce::StringArray PatternLibrary::allTags() const
{
    juce::StringArray t;
    for (auto& i : items)
        for (auto& tag : i.tags)
            if (! tag.startsWith ("bank ")) t.addIfNotAlreadyThere (tag);
    t.sort (true);
    t.insert (0, "All tags");
    return t;
}

void PatternLibrary::setImported (const juce::MemoryBlock& data, const juce::String& source)
{
    items.erase (std::remove_if (items.begin(), items.end(), [] (auto& i) { return i.category == "Imported"; }), items.end());
    importedCount = 0;
    const int n = (int) data.getSize() / syx777::kPatternBytes;
    auto* bytes = static_cast<const uint8_t*> (data.getData());
    for (int p = 0; p < n; ++p)
    {
        const auto* pat = bytes + p * syx777::kPatternBytes;
        if (! syx777::hasNotes (pat)) continue;
        LibraryPattern lp;
        lp.name = source + " " + juce::String (p / 16 + 1).paddedLeft ('0', 2) + "-" + juce::String (p % 16 + 1).paddedLeft ('0', 2);
        lp.category = "Imported";
        lp.tags = { "777", "imported" };
        lp.length = fromLegacy777 (pat, lp.steps);
        items.push_back (std::move (lp));
        ++importedCount;
    }
}

static juce::File favouritesFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("Neptune Precision AudioWare").getChildFile ("Photon333 Favourites.txt");
}

void PatternLibrary::loadFavourites()
{
    auto f = favouritesFile();
    if (f.existsAsFile())
        favourites = juce::StringArray::fromLines (f.loadFileAsString());
    favourites.removeEmptyStrings();
}

void PatternLibrary::saveFavourites() const
{
    auto f = favouritesFile();
    if (f.getParentDirectory().createDirectory().wasOk())
        f.replaceWithText (favourites.joinIntoString ("\n"));
}

void PatternLibrary::toggleFavourite (const juce::String& key)
{
    if (favourites.contains (key)) favourites.removeString (key);
    else favourites.add (key);
    saveFavourites();
}
}
