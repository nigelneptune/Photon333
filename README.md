# Neptune Photon 333 (v0.1.4)

**Neptune Precision AudioWare · Planet Neptune Enterprises**

Photon 333 is a clean-room acid bassline synthesizer that plays one note at a time in true stereo (C++20 / JUCE 8). It is
built for **Windows VST3** and **macOS AU** (plus VST3 and Standalone). Its architecture
and left-to-right workflow are modelled on the Future Retro FR-777 (2026 reissue), so
777 players find every control where their hands expect it. It contains no Future Retro
code, firmware, samples or artwork. "FR-777" and "Future Retro" are trademarks of their
owner, and the names appear here only to describe compatibility of workflow.

## Envelopes, accent and mods

* **Envelope Mode**: *303* (default) holds the VCA while the gate is open with a slow
  exponential sag, so tied and slid lines sing; *Blip* is the 777's short analog blip,
  set by Accent Decay + Main Decay. Both end every note with an exponential tail (no cliff).
* **Attack, Sustain, Curve** (v0.1.3): the VCA falls from its peak to **Sustain** over Accent
  Decay + Main Decay, in both modes and in the Gate shape, then **Release** starts when the
  note ends. Sustain 100 % holds the note; lower it to make long notes short. The Mode and
  Shape switches move Sustain to their natural setting unless you have set it yourself.
  **Flt Sustain** does the same for the filter envelope. **TIGHT** restarts the oscillators
  on every pluck.
* **Legato / slide** never retriggers the filter envelope, the VCA or the accent sweep, so
  cranked drive and resonance give a sustained scream instead of repeated plucks.
* **Accent** stacks on the sweep capacitor (charge time grows with Resonance, like the
  original circuit) and boosts the filter sweep without choking the VCA.
  **Acc Flt Decay** sets the accented filter decay (303: about 200 ms).
* **777 / 303 MODS** row, after the published hardware mods (see `docs/MODS.md`):
  Env Mod+, Accent+, Rubberduck, Pre Drive (pre-filter overdrive), Zero Glide.
  **MANUAL**: hold ACC / SLIDE to force accent or slide on the next notes.

## Stereo

* **Spread** 0 % (default): one voice, identical on both sides. Above 0 %: a second complete
  voice plays the right side, detuned by up to +/-6 cents, with the filters up to a third of an
  octave apart and a small oscillator phase offset. The difference is high-passed at about 90 Hz,
  so the bass stays centred. The second voice costs no CPU while Spread is at 0 %.
* **Phaser** and **Chorus** process left and right separately. *Wide* chorus and **Width** only
  touch the side signal, so they add nothing to the mono sum.
* **FX Trim** sets the level after phaser and chorus, only while one of them is on.
* A mono output bus always plays the single centred voice.

## Monitor

Right-click for **Amp** or **Filter**, or click the name above the curves. The active curve is
bright and has drag points: Attack, Decay + Sustain and Release for Amp; Decay + Sustain for
Filter. **SUS** is the active envelope's Sustain. The wheel sets Curve; **PWR** stops the timer,
the drawing and the audio capture.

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
   ── voice runs at HQ 4x or Eco 2x oversampling (latency always reported as HQ; Eco is delay-compensated) ──
   ── output: Boost 0/+6/+12 dB ─► Width (mono-sum exact) ─► Safety limiter (-1 dBFS) ──
```

Sequencer/MIDI: 64-step sequencer (host-synced or internal clock), or MIDI notes (mono,
last-note priority; overlapping notes slide; velocity ≥ 100 = accent). While the
sequencer runs with **Key Trans** on, incoming MIDI notes transpose the pattern
(C4 = no transpose).

## Front-panel layout (2026 order, left → right)

| Row | Sections |
|---|---|
| Header | Neptune emblem (About) · A / B / A>B comparator · factory preset menu · skin menu · MENU |
| 1 | **Oscillator A** (Control, Pitch, Fine, Shape, Level, Sub Level) · **Decay** (Accent, Main) · **Amplifier** (Shape, Bass, Gain Type, Overdrive, Accent, Sustain, Release, Volume) |
| 2 | **Oscillator B** (Control, Pitch, Detune, Shape, Level, Sub Level, Sync) · **Noise / Drift** · **Filter** (Gain, Slope 3/7, Cutoff, Resonance, Res Max, Accent, HPF Cutoff) |
| 3 | **Glide** · **Pitch Modulation** · **Filter Modulation** · **LFO** |
| 4 | **Envelope** (Mode, Attack, Curve, Flt Sustain, Acc Flt Decay, Tight) / **Monitor** (waveform + envelopes, PWR) / **777 / 303 Mods** / **Manual** / **Stereo** (Spread, Width) / **Output** (Boost, Limit, Quality) |
| 5 | **Distortion** (On, Type, Drive, Tone, Mix, Trim) / **Chorus** (On, Style, Rate, Depth, Blend) / **Phaser** (On, Rate, Depth, Feedback, Mix) / **Master FX** (FX Trim, Bypass) |
| Strip | **Clock** (Run, Host Sync, Tempo, Swing, Humanize) · **Pattern** (Rate, Length, Chain 1-8, Transpose, Key Trans) · **Information** OLED · **Remix** (X, Active, Y) · **Edit** · **Step Editor** (Gate, Note, Octave, Accent, Slide, Tie, Prob, Ratchet) · **Pattern Select** 1-16 |
| Tools | Undo · Redo · Nudge < > · RND + scale / root / density · Bake Remix · Browse · Import .syx · Drag MIDI |

**Basic Mode** (BASIC button or menu) swaps to a lean panel: Mode, Slope, Wave, Osc B Mix, Cutoff,
Resonance, Env Amount, Decay, Accent, Slide, Amp Decay, Sustain, Level, sixteen step lights,
transport and effect switches. Both views drive the same parameters.

**Step editor.**
* Click to toggle Gate, Accent, Slide or Tie, and click to cycle Ratchet.
* Drag sideways along **Accent**, **Slide** or **Tie** to paint a run of steps. The first cell
  decides: start on an empty cell to paint, on a lit one to erase.
* Drag vertically to set Note, Octave or Probability.
* **Drag right across the Gate lane** to hold a note over several steps (ties). Tie is not
  Slide: a tie sustains the same note with no new attack.
* Every gesture is one undo step. Undo also covers RND, Bake Remix, Nudge, Clear, Paste,
  library loads and SysEx import (64 levels, all on the message thread).

**Right-click** any knob, switch or button for *MIDI Learn* or *Clear mapping*. Mappings are
saved in the session. Right-click the panel background (or press **MENU**) for:
* Output Boost (0 dB default / +6 / +12) and Safety Limiter;
* Stereo Spread, Stereo Width and Eco/HQ oversampling;
* UI Scale 75–150 % and Reset Size;
* Skin;
* MIDI Learn Last Touched, Clear MIDI Mappings, Panic;
* Init Patch (Dry), Copy/Paste Pattern, Reset Sequencer;
* Pattern Library, SysEx import, user presets, A/B, About.

**Skins** change visuals only, with no DSP or parameter-ID changes:
1. *Neptune Blue*: the default; brushed metallic blue.
2. *Neptune Green*: brushed green with high-contrast legends and a matching OLED.
3. *Classic 1997*: grey/silver.
4. *2026 Reissue*: matte black with white/amber.
5. *Hardware Edition*: anodised graphite/slate faceplate with horizontal grain, engraved
   legends, machined silver knobs (knurled skirt, specular cap, pointer line), tactile switches.
6. *Neptune Ice*: light brushed aluminium, ink legends, ice-blue accents.

Hover any control for its exact value and unit. **Double-click the value readout** under a knob
to type an exact value: units are optional (`2.5k`, `1.2 s`, `85%`), values are clamped,
choices match case-insensitively (`saw`, `16` or `1/16`). Enter sets it, Esc cancels, and
clicking anywhere else closes the box: a valid new number is kept, anything else changes nothing.
Keyboard focus then goes straight back to the DAW.

## Sequencer

* Sample-accurate host sync. The grid is locked to host PPQ, so loops, jumps, stop/start
  and tempo changes re-lock cleanly; a restart lands on beat 1.
* **Chain** plays 2–8 consecutive pattern slots in sequence.
* **Humanize** adds up to ±7 % of a step of timing jitter and gentle accent variation. It
  is deterministic and leaves the loop's downbeat alone.
* **RND** writes a new line in the chosen scale and root. Density sets how many gates; the
  slide, accent and tie amounts are set to musical defaults. Step 1 is always the root.
* **Drag MIDI**: drag the pad onto a DAW track to drop the current pattern as a `.mid`
  clip. Ties become long notes, slides overlap the next note slightly, and accents are
  velocity 120 (other notes 90).

## Pattern library

**BROWSE** opens a read-only library with category and tag filters and ★ favourites.
Loading a pattern copies it into the current slot, so factory content is never modified.
* **Factory**: 32 original Neptune patterns, tagged (classic, rolling, ratchet, tie, techno …).
* **777 Patterns**: the 256 patterns of an FR-777 pattern-bank dump, built in (banks 1–16 ×
  16). They are decoded clean-room from SysEx; see `docs/SYSEX_777.md`.
* **Imported**: any FR-777 pattern `.syx` you import. Song dumps are recognised, but
  importing songs is not supported yet.

## Parameter IDs

All IDs are in `Source/Parameters.h` and are identical across VST3/AU. **Never rename one.**
v0.1.1 only *appended* IDs: `osc_drift amp_release out_boost out_limiter out_width os_mode
seq_humanize seq_chain rnd_scale rnd_root rnd_density`. v0.1.2 appended `env_mode acc_fltDecay
pre_drive mod_rubber mod_envPlus mod_accPlus mod_zeroGlide man_accent man_slide`.
v0.1.3 appended `amp_attack amp_sustain fenv_sustain env_curve osc_retrig fx_bypass`, `fx_dist*`,
`fx_ch*` and `fx_ph*`. v0.1.4 appended `stereo_spread fx_trim`.

The saved state is the APVTS tree plus these children: `PATTERNS`, `MIDIMAP`, `AB` and
`IMPORTED`, and properties for the skin, window scale, preset, Basic Mode, monitor power, step page and last
library selection, plus `version`. v0.1.0 sessions load
unchanged, and their skin choice is migrated. Sessions saved before v0.1.2 load in **777 Blip**
envelope mode with every mod off, so they keep sounding as they did.

## Factory presets

All presets ship at 0 dB Output Boost and peak at or below **-6 dBFS** (checked in CI by
`PhotonPresetTest`), leaving hardware-style headroom. The +6 / +12 dB boosts stay in the menu.
The default sound on first load is **01 Neptune Saw Blip**.
1. Neptune Saw Blip (default, by Nigel Neptune)
2. Neptune Saw Blip 2 (by Nigel Neptune; Osc A is Fixed, so it plays one pitch)
3. Dry Saw Pillar
4. Dry Square Pillar
5. Classic 303 Rain
6. Squelch Walk
7. 7-Pole Sub Anchor
8. Acid Stab & Decay
9. FM Laser Bass
10. Hard Sync Screamer
11. Liquid Slide Lead
12. Percussive Zap
13. Creamy Blip
14. Creamy Blip Deep
15. Creamy Blip Rolling
16. Creamy Blip Accent Swell (Accent+)
17. Creamy Blip Rubberduck
18. Creamy Blip 7-Pole
19. Creamy Blip Squelch Drive (pre-filter drive)
20. Creamy Blip Sub Pluck
21. Diode Acid Scream (distortion)
22. Ice Chorus Line (chorus)
23. Phased Pluck (phaser)
24. Monster Stereo Acid (Spread + Wide chorus)
25. Twin Phase Drive (Spread + distortion + phaser)
26. Wide Open Blip (Spread + Ensemble chorus)

The two *Pillar* presets are dry, mono (0 % width) reference tones: one held C2 note over
16 tied steps. Patterns are written in a small text DSL in `Source/Presets.cpp`, for
example `"A1 ~ A1a A2s - C2r3p70"` (`~` = tie, `-` = rest).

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

## Known limitations

* There is no external audio or CV input yet; it needs a sidechain bus.
* FR-777 **song** dumps are detected but not imported.
* The 777 step decode is best-effort: pitch, gate, accent and slide are mapped, other bits
  are not (`docs/SYSEX_777.md`).
* The hard-sync edge is not BLEP-corrected; oversampling covers it.
* The [E]-graded constants in `docs/DSP_CALIBRATION.md` still need A/B tuning against
  real hardware.