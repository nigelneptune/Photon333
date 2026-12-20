# Neptune Photon 333 (v0.1.0)

**Neptune Precision AudioWare · Planet Neptune Enterprises**

Photon 333 is a clean-room monophonic acid bassline synthesizer (C++20 / JUCE 8). It is
built for **Windows VST3** and **macOS AU** (plus VST3 and Standalone). Its architecture
and left-to-right workflow are modelled on the Future Retro FR-777 (2026 reissue), so
777 players find every control where their hands expect it. It contains no Future Retro
code, firmware, samples or artwork. "FR-777" and "Future Retro" are trademarks of their
owner, and the names appear here only to describe compatibility of workflow.

## Signal flow

```
 ┌ Osc A (PolyBLEP saw↔square, analog tilt) ─┐
 │ Sub A (-1 oct)                             │
 │ Osc B (+ VCO-B pitch env, hard sync A>B)   ├─► Mixer ─► Pre-filter GAIN ─► ZDF ladder ─► Bass ─► Overdrive ─► VCA ─► HPF ─► DC ─► Vol
 │ Sub B (-1 oct)                             │   (soft     (0-24 dB knee)    3-pole 18 dB      Norm/   Normal/      Env/
 └ Noise ─────────────────────────────────────┘    knee)                       7-pole 42 dB      Boost   Phase        Gate
        ▲ exp FM B>A / A>B                                 ▲ cutoff = knob + filter env (accent→shortest decay)
                                                           │  + accent capacitor (stacking) + keytrack Normal/Warp
                                                           │  + Osc B audio-rate mod + LFO
   ──────────── whole voice runs at 4x oversampling (JUCE half-band FIR, latency reported) ────────────
```

Sequencer/MIDI: 64-step sequencer (host-synced or internal clock), or MIDI notes (mono,
last-note priority; overlapping notes slide; velocity ≥ 100 = accent). While the
sequencer runs with **Key Trans** on, incoming MIDI notes transpose the pattern
(C4 = no transpose).

## Front-panel layout (2026 order, left → right)

| Row | Sections |
|---|---|
| 1 | **Oscillator A** (Control, Pitch, Fine, Shape, Level, Sub Level) · **Decay** (Accent, Main) · **Amplifier** (Shape Env/Gate, Bass, Gain Type, Overdrive, Accent, Volume) |
| 2 | **Oscillator B** (Control, Pitch, Detune, Shape, Level, Sub Level, Sync) · **Noise** · **Filter** (Gain, Slope 3/7, Cutoff, Resonance, Res Max, Accent, HPF Cutoff) |
| 3 | **Glide** · **Pitch Modulation** (Shape/Amount B>A, Shape/Amount A>B, Decay, Amount) · **Filter Modulation** (Type, CV Amount, Osc B Shape/Amount, Env Decay, Env Amount) · **LFO** (Rate, Shape, Dest, Amount) |
| Strip | **Clock** (Run, Host Sync, Tempo, Swing) · **Pattern** (Rate, Length 1-64, Transpose, Key Trans) · **Information** OLED · **Remix** (X, Active, Y) · **Edit** (pages 1-64, Clear, Copy, Paste, Rotate) · **Step Editor** (Gate, Note, Octave, Accent, Slide, Prob, Ratchet) · **Pattern Select** 1-16 |

Step editor: click toggles Gate/Accent/Slide, click cycles Ratchet, drag vertically for
Note/Octave/Probability, right-click a note to reset it. Pattern changes are cued to
the loop point, as on hardware.

**Skins** (header menu; visuals only, with no DSP or parameter-ID changes): *Neptune Blue*
(default, brushed metallic blue), *Classic 1997* (grey/silver, red LEDs), *2026 Reissue*
(matte black, white legends, amber OLED). The skin crossfades, and the choice is saved
with the session. The editor is freely resizable from 50 % to 150 % with a locked aspect
ratio, and everything is drawn as vectors, so it stays sharp at any size. The panel font
uses Eurostile/Microgramma if installed, then Bahnschrift (Windows), then the system sans.

## Parameter IDs

All IDs are in `Source/Parameters.h` (version hint 1) and are identical across VST3/AU.
**Never rename one.** State = APVTS tree + `PATTERNS` child (16 × 64 packed steps) +
`skin` + `program`.

## Factory presets (with patterns)

1. Classic Squelch 3P · 2. Bubble Square Acid · 3. Seven-Pole Screamer · 4. FM Laser Bass ·
5. Swung Ratchet Groove · 6. Phase Crunch · 7. Warp Cross-Mod · 8. Sub Rumble Techno (32 steps)

Patterns are written in a small text DSL in `Source/Presets.cpp`, e.g. `"A1 A1a A2s - C2r3p70"`.

## Real-time safety

`processBlock` makes no allocations and takes no locks. It does no I/O and no
string/UI work. Parameters are read from cached `std::atomic<float>*`. Pattern data is
`std::atomic<uint32_t>`, and events go into fixed arrays. The UI reads live data
(playing step, live cutoff, BPM) through atomics only. Denormals are flushed with
`ScopedNoDenormals`. NaN/Inf guards reset the filter and output silence.

## Build

Requirements: CMake ≥ 3.22, a C++20 compiler. On Windows that is Visual Studio 2022
**with the Windows 10/11 SDK workload**. On macOS it is Xcode 15+. JUCE 8.0.4 is fetched
automatically.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target NeptunePhoton333_VST3 NeptunePhoton333_Standalone PhotonDspTest
```

```bash
cmake -S . -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target NeptunePhoton333_AU NeptunePhoton333_VST3
auval -v aumu Ph33 Nptn
```

Artefacts: `build/NeptunePhoton333_artefacts/Release/{VST3,AU,Standalone}/`.

CI (`.github/workflows/build.yml`) builds Windows VST3 + Standalone and macOS universal
AU + VST3. It runs the DSP torture test on both, `pluginval` (strictness 5) on Windows,
and `auval -strict` on macOS, then uploads the plugins as workflow artefacts.

Codes: manufacturer `Nptn`, plugin `Ph33`, bundle `com.planetneptune.photon333`.

## Known limitations (v0.1.0)

* No external audio / CV input yet. The hardware's Filter In and Audio In need a sidechain bus.
* Song mode (chaining patterns) is not implemented; the 16 pattern slots are cued live.
* The hard-sync edge is not BLEP-corrected; 4x oversampling covers it.
* All [E]-graded constants in `docs/DSP_CALIBRATION.md` should be A/B-tuned against real hardware.
* Pattern edits are not undoable.
