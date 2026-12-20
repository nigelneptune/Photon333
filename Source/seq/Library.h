#pragma once
#include "PatternTools.h"

namespace Photon
{
/** One read-only library entry. Loading copies it into a user slot; the
    library itself is never written, so reference patterns cannot be overwritten. */
struct LibraryPattern
{
    juce::String name, category;        // category: "Factory", "777 Patterns", "Imported"
    juce::StringArray tags;
    PatternSteps steps {};
    int length = 16;
    juce::String key() const { return category + "/" + name; }
};

/** Message-thread library of factory, 777 and imported patterns + favourites. */
class PatternLibrary
{
public:
    PatternLibrary();

    const std::vector<LibraryPattern>& all() const noexcept { return items; }
    juce::StringArray categories() const { return { "All", "Favourites", "Factory", "777 Patterns", "Imported" }; }
    juce::StringArray allTags() const;

    /** Replace the "Imported" category with decoded legacy patterns. */
    void setImported (const juce::MemoryBlock& legacy32BytePatterns, const juce::String& sourceName);
    int numImported() const noexcept { return importedCount; }

    bool isFavourite (const juce::String& key) const { return favourites.contains (key); }
    void toggleFavourite (const juce::String& key);

private:
    void loadFavourites();
    void saveFavourites() const;
    std::vector<LibraryPattern> items;
    juce::StringArray favourites;
    int importedCount = 0;
};
}
