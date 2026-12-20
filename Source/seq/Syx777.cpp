#include "Syx777.h"

namespace Photon::syx777
{
extern const uint8_t kBank777[8192];

const uint8_t* builtInBank() noexcept { return kBank777; }

LegacyStep decodeStep (const uint8_t* p, int s) noexcept
{
    LegacyStep st;
    const uint8_t nb = p[s * 2], fb = p[s * 2 + 1];
    st.pitch  = (nb & 0x1F) + ((nb & 0x80) != 0 ? 12 : 0);
    st.gate   = (fb & 0x08) != 0;
    st.accent = (fb & 0x80) != 0;
    st.slide  = (fb & 0x01) != 0;
    return st;
}

bool hasNotes (const uint8_t* p) noexcept
{
    for (int s = 0; s < kStepsPerPattern; ++s)
        if (decodeStep (p, s).gate) return true;
    return false;
}

DumpResult parse (const void* data, size_t size)
{
    DumpResult r;
    auto* b = static_cast<const uint8_t*> (data);
    if (b == nullptr || size < 12) { r.message = "File is too small to be a SysEx dump."; return r; }

    int kind = -1, dataMsgs = 0, otherMaker = 0, badBlocks = 0;
    juce::MemoryBlock decoded;

    size_t i = 0;
    while (i < size)
    {
        if (b[i] != 0xF0) { ++i; continue; }
        size_t end = i + 1;
        while (end < size && b[end] != 0xF7) ++end;
        if (end >= size) break;                                   // truncated final message
        const size_t len = end - i + 1;                           // includes F0..F7

        if (len < 6 || b[i + 1] != 0x07 || b[i + 3] != 0x77) { ++otherMaker; i = end + 1; continue; }

        if (len == 11)
        {
            kind = b[i + 4];
        }
        else if (len >= 16)
        {
            // payload = bytes after the index byte, excluding checksum and F7
            const uint8_t* pl = b + i + 5;
            const size_t plLen = len - 7;
            if (plLen % 8 != 2 && plLen % 8 != 0) { ++badBlocks; i = end + 1; continue; }
            for (size_t g = 0; g < plLen; g += 8)
            {
                const size_t n = std::min<size_t> (8, plLen - g);
                const uint8_t msb = pl[g + n - 1];
                for (size_t k = 0; k + 1 < n; ++k)
                {
                    const uint8_t v = (uint8_t) (pl[g + k] | (((msb >> k) & 1) << 7));
                    decoded.append (&v, 1);
                }
            }
            ++dataMsgs;
        }
        i = end + 1;
    }

    if (dataMsgs == 0)
    {
        r.message = otherMaker > 0 ? "This SysEx file is not an FR-777 dump (unknown manufacturer/model)."
                                   : "No FR-777 data blocks were found in this file.";
        return r;
    }

    if (kind == 1)
    {
        r.kind = DumpResult::Songs;
        r.message = "FR-777 song dump detected (" + juce::String ((int) decoded.getSize() / 7168)
                  + " songs). Song import is not supported yet - send a pattern bank dump instead.";
        return r;
    }

    const int pats = (int) decoded.getSize() / kPatternBytes;
    if (pats <= 0) { r.message = "The dump contained no complete patterns."; return r; }

    r.kind = DumpResult::Patterns;
    r.numPatterns = juce::jmin (pats, 256);
    r.patternData.append (decoded.getData(), (size_t) r.numPatterns * kPatternBytes);
    r.message = "Imported " + juce::String (r.numPatterns) + " FR-777 patterns"
              + (badBlocks > 0 ? " (" + juce::String (badBlocks) + " damaged blocks skipped)" : juce::String())
              + ".";
    return r;
}
}
