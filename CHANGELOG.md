# Changelog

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
