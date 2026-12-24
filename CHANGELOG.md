# Changelog

## v0.1.4

**True stereo**
* New **Spread** knob. At 0 % (the default) the synth is one centred voice, identical on both
  sides. Turn it up and a second complete voice, with its own oscillators, filter and
  distortion, plays the right side, slightly detuned and filtered apart. The bass stays centred.
* **Phaser** and **Chorus** are now true stereo: left and right have their own delay lines and
  all-pass chains and sweep at different points. Both are clearly wider than before.
* **Width** is stronger, also opens up stereo that is already there, and never changes the mono sum.
* New **FX Trim** (-12 to +6 dB) after the phaser and chorus. It acts only while one of them is on.
* On a mono track the plugin plays the single centred voice, so nothing cancels.
* The VST3 is no longer listed in the "Mono" category.
* Sessions from older versions keep Spread at 0 %. If they use the chorus, the phaser or Width,
  those effects sound wider than they did.

**Panel**
* **Click anywhere to leave a value box.** A number you typed is kept; an untouched, empty or
  unreadable box leaves the control as it was. Enter still sets and Esc still cancels.
* **Monitor**: right-click to choose the Amp or Filter envelope, or click its name. Both curves can
  be dragged. The unexplained "S 57%" is now "SUS", the Sustain of the active envelope.
* New STEREO section, FX Trim beside BYPASS, Spread in Basic Mode.
* LEDs no longer glow, corners are squarer, step numbers sit above the cells, and the display
  shows the loaded preset and MONO / STEREO instead of repeating the product name.
* Menus close safely if the plugin window is closed while they are open.

**Presets**: 24 Monster Stereo Acid, 25 Twin Phase Drive, 26 Wide Open Blip.

## v0.1.3

**Project recall**
* A reopened DAW project restores the exact patch: every parameter, all 16 patterns and the
  names of the library patterns loaded into them, A/B slots, effects and FX Bypass, Basic or
  full view, monitor power, step page, skin, window size and the last library selection.
* The host now sees a single program ("Current Patch"). Before, a host could send a saved
  program number after our state and replace the patch with a factory preset. Factory presets
  are chosen from the plugin's own preset box.
* Parameters missing from an older session are filled with the value that keeps its sound.

**Attack and note length**
* Notes hit at the same moment every time: the oscillators restart on each plucked note, the
  VCA opens in 1 ms, and the accent sweep charges faster. **TIGHT** off restores free-running
  oscillators. Notes placed end to end in a DAW now pluck instead of sliding into each other.
* Reported latency now covers only the filter that really delays the sound.
* New **Sustain** on the amplifier, **Flt Sustain** on the filter envelope, **Attack** and
  **Curve**. Decay now falls to the Sustain level in every mode and in the Gate shape, so a
  full-length note can be made short. Sustain at 100 % holds, as before.
* Sequencer steps on an audio-block boundary can no longer be skipped or doubled.

**Effects**
* **Distortion**: Warm Drive, Diode Clip, Hard Fuzz, Scoop Metal, Wave Fold, Bit Edge, with
  Drive, Tone, Mix and Trim. **Chorus**: Classic, Ensemble, Wide, Tight, with Rate, Depth and
  Blend. **Phaser**: Rate, Depth, Feedback, Mix. **FX BYPASS** switches off all three.

**Panel**
* **Basic Mode** (BASIC / FULL): the core controls and sixteen step lights.
* **Waveform and envelope monitor** with a power button that stops its timer, drawing and audio
  capture. Drag the envelope for decay and sustain, use the wheel for the curve.
* Toggle switches redrawn: the cap has its own slot and never covers a label. Click a label to
  choose it. Saw and square icons at the waveform knobs.
* Drag across the Accent, Slide or Tie lane to paint or erase steps in one gesture.

**CPU**
* Unused oscillators, filters and effects are skipped, settings are recalculated only when they
  change, and the voice sleeps when silent. The panel redraws only what changed, and hidden
  panels run no timers.

**Presets**
* *01 Neptune Saw Blip* (new default) and *02 Neptune Saw Blip 2* by Nigel Neptune. The earlier
  presets move to 03-20; old sessions are renumbered. New: 21 Diode Acid Scream, 22 Ice Chorus
  Line, 23 Phased Pluck.

## v0.1.2

**Sound**
* New **Envelope Mode**: *303* (VCA holds while gated, slow exponential sag) or *777 Blip*.
  Default for new sessions: 303. Older sessions load in Blip, so they sound as before.
* Fixed the hard-cut decay cliff: every note ends with an exponential tail (14 ms minimum).
* Fixed repeated distortion plucks: legato and slid notes keep the filter envelope, VCA
  and accent state, so high drive + resonance gives a sustained scream.
* Accent reworked: sweep capacitor charge time follows Resonance and stacks on consecutive
  accents; accented notes get their own filter decay (**Acc Flt Decay**, default 200 ms);
  accent no longer shortens the VCA.
* Filter envelope has a short slewed attack; square-wave pulse width narrows slightly with pitch.
* Resonance gain compensation is now subtle (`1 + 0.9·res`) instead of up to +11 dB.
* New **Pre Drive** (pre-filter overdrive) alongside the existing post-filter Overdrive.
* **777 / 303 mods**: Env Mod+ (×1.47), Accent+ (×2.1), Rubberduck (env-mod slew),
  Zero Glide, Manual Accent and Manual Slide (hold buttons). See `docs/MODS.md`.

**Headroom**
* Every factory preset peaks at or below -6 dBFS at 0 dB boost, checked in CI by the new
  `PhotonPresetTest`. The safety limiter ceiling is now -1 dBFS and is only a safety net.

**Presets**
* New **Creamy Blip** pack (11–18): saw, env mod near the top, medium creamy decay,
  Bass Boost on. *11 Creamy Blip* is the default sound. Presets 1–10 keep their numbers.

**UI**
* Value readout under every knob; double-click to type an exact value (units optional,
  clamped; choices case-insensitive, `1/16` style divisions; Esc cancels; focus returns
  to the DAW). The editor (`Neptune::InlineValueEditor`) is shared across the suite.
* Two new skins: **Hardware Edition** (anodised graphite faceplate, engraved legends,
  machined silver knobs, tactile switches, rack screws) and **Neptune Ice**.
* New panel row: ENVELOPE, 777 / 303 MODS, PERFORMANCE, OUTPUT.
* About: main developer credit, splitstems.com (with description), scribesim.co.uk,
  SoundCloud, and a version badge.

**Compatibility**
* Parameter IDs only appended. Saved patterns, the loaded pattern file and the 777 bank
  are unchanged.

## v0.1.1

**UI**
* Four skins: Neptune Blue (default), **Neptune Green** (new), Classic 1997 and
  2026 Reissue. v0.1.0 sessions keep their skin.
* Hover tooltips show exact values and units.
* About overlay with the Neptune emblem, links, a safety note and diagnostics.
* UI Scale presets (75–150 %) and Reset Size.
* Utility menu on right-click or the MENU button.
* MIDI Learn: right-click any control. Mappings are saved with the session.
* A/B comparator with Copy A > B.
* Panic, Init Patch (Dry) and Reset Sequencer.

**Sequencer**
* Ties (multi-step notes): drag across the Gate lane, or use the Tie lane.
* RND with scale, root and density.
* Bake Remix, Nudge, Chain (2–8 patterns) and Humanize.
* Bounded undo/redo (64 levels).
* Drag the pattern to the DAW as MIDI.

**Patterns**
* Pattern library: 32 factory patterns, the 256 **777 Patterns**, Imported, and
  Favourites, with tag filters.
* FR-777 pattern-bank `.syx` import.

**Sound**
* Ten new factory presets, all at 0 dB boost, including the dry *Pillar* reference tones.
* New controls: Drift, Amp Release, Output Boost (0 / +6 / +12 dB), Safety Limiter
  (−0.3 dBFS) and Stereo Width (Haas-safe, mono-sum exact, 0 % by default).
* Eco 2x / HQ 4x oversampling with constant reported latency.

**Compatibility**
* Parameter IDs were only appended. Saved sessions from v0.1.0 load unchanged.

## v0.1.0

* First release: clean-room FR-777-style voice and sequencer. Windows VST3 passes
  pluginval strictness 5, and the macOS AU passes `auval -strict`.
