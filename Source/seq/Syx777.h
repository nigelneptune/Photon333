#pragma once
#include <juce_core/juce_core.h>
#include <cstdint>

// ============================================================================
//  FR-777 legacy SysEx support (clean-room, reverse-engineered from dumps).
//
//  Framing observed in real dumps:
//    header   F0 07 <dev> 77 <kind> 10 00 00 <blocks> 00 F7      (11 bytes)
//             kind 00 = pattern bank, 01 = songs; blocks = 4 KB units
//    data     F0 07 <dev> 77 <index> <586 packed bytes> <chk> F7  (593 bytes)
//             586 bytes = 7-in-8 packing, 7 data bytes then 1 byte holding
//             their bit 7s (bit k -> data byte k) => 512 decoded bytes.
//  Pattern bank: 256 patterns x 16 steps x 2 bytes.
//    byte 0  bits 0-4 pitch (semitones above C1), bit 7 = +1 octave
//    byte 1  bit 3 gate (note on), bit 7 accent, bit 0 slide/glide;
//            remaining bits carry pattern-level data that is not mapped yet.
//  Songs dump: 16 songs x 7168 bytes (detected, not imported yet).
//  The step-bit mapping is a best-effort statistical decode: see docs.
// ============================================================================
namespace Photon::syx777
{
inline constexpr int kPatternBytes = 32;
inline constexpr int kStepsPerPattern = 16;

struct LegacyStep
{
    int  pitch  = 0;     // semitones above C1
    bool gate   = false;
    bool accent = false;
    bool slide  = false;
};

struct DumpResult
{
    enum Kind { Invalid, Patterns, Songs };
    Kind kind = Invalid;
    int  numPatterns = 0;
    juce::String message;            // human-readable summary or error
    juce::MemoryBlock patternData;   // numPatterns * 32 decoded bytes
};

/** Parses a whole .syx file. Message thread only (allocates). */
DumpResult parse (const void* data, size_t size);

/** Decodes one step from a 32-byte legacy pattern. */
LegacyStep decodeStep (const uint8_t* pattern32, int step) noexcept;

/** True if the legacy pattern has at least one gated step. */
bool hasNotes (const uint8_t* pattern32) noexcept;

/** The built-in "777 Patterns" bank (256 x 32 bytes). */
const uint8_t* builtInBank() noexcept;
inline constexpr int kBuiltInPatterns = 256;
}
