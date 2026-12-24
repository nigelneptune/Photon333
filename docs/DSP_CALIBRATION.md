# Photon 333 — DSP research & calibration notes (v0.1.0)

Every constant in `Source/dsp/Voice.cpp` (`namespace cal`) and `Source/dsp/DspCore.h`
is listed here with **where it came from**. Three source grades:

| Grade | Meaning |
|---|---|
| **[M]** | Stated in the 1997 FR-777 operator's manual (behaviour, not numbers, unless quoted) |
| **[P]** | Visible on the 2026 reissue front/rear panel photos |
| **[T]** | Derived from filter / circuit theory, exact |
| **[E]** | Engineering estimate. No hardware measurements were available. **Tune against a real unit before v1.0** |

The manual describes controls and behaviour but gives almost no electrical numbers, and
Future Retro publishes no curves. Everything marked [E] is a starting point picked to
sound right against well-known 303/777 recordings. It is not a measurement.

---

## 1. Architecture: what changed from 1997 to 2026

| Block | 1997 (manual) | 2026 reissue (panel photo) | Photon 333 |
|---|---|---|---|
| Osc A / B controls | CV int/ext, Frequency (~1.66 oct), Waveform (saw↔square continuous), Level [M] | Control, Pitch, Shape, Level, **Sub Level on both oscillators** [P] | Control (Keyed/Fixed), Pitch ±12 st, Fine/Detune ±50 ct, Shape, Level, Sub Level |
| Sub osc | Sub B fixed; Sub A shared with the external input [M] | Dedicated Sub A and Sub B [P] | Sub A + Sub B, −1 oct square |
| External / audio in | Filter In jack [M] | Filter input + separate Audio input [P] | Not in v0.1 (needs a sidechain bus) |
| Pitch modulation | Wave B, Amount A, Wave A, Amount B, Env Decay, Env Amount [M] | Shape/Amount for B→A and A→B, Decay, Amount [P] | Same 6 controls, plus a Hard Sync A→B switch (software addition) |
| Filter | Gain, 3/7-pole slope, Cutoff, Resonance, Res Max, Accent, High Pass [M] | Same, the HP knob is labelled "HPF Cutoff" [P] | Same |
| Filter modulation | CV Type normal/off/warp, CV Amount, Wave B, Mod Amount, Env Decay, Env Amount [M] | Type normal/warp, Amount, From-Osc-B shape/amount, Filter-env decay/amount [P] | Same (Off / Normal / Warp) |
| Amplifier | Accent Decay, Env Decay, Shape gate/env, Bass normal/boost, OD normal/phase, Overdrive, Accent, Volume [M] | Same; "OD type" is labelled **Gain Type** [P] | Same |
| Sequencer | 16 steps max (4/4) or 12 (3/4), 256 patterns, 16 songs, 20–250 BPM, transpose ±36 [M] | Memory (Song/Bank/Clear/Rotate), **Remix X/Y + Active**, OLED info screen showing bank, swing %, BPM, 1/16, Edit (Time/Trans/Accent/Glide/Loop/Swing), Copy/Paste, 16 pattern keys, Run/Cue [P] | 16 patterns × **64 steps**, per-step prob/ratchet, swing 50–75 %, Remix X/Y, copy/paste/clear/rotate, 20–300 BPM, host sync |
| I/O | CV/Gate/Accent in+out, Filter in, MIDI in/out, 12 V AC [M] | Pitch/Gate/Accent/Filter/Audio in, Pitch/Gate/Accent out, MIDI in/**thru**/out, 15 V DC [P] | MIDI in, notes and transpose. No CV in v0.1 |
| Tempo-synced LFO | — | — | Software addition, as specified in the brief |

Signal route (manual block diagram, kept exactly):
`Osc A + Sub A + Osc B + Sub B + Noise → pre-filter gain → low-pass (3/7-pole) → bass response → distortion (normal/phase) → amplifier → high-pass → out`.

---

## 2. Filter curves

**Topology:** N identical one-pole TPT stages + global feedback, solved with zero delay
each sample (`ZdfCascade<N>`). Input saturation is a `tanh` applied after the implicit
solve, as in the classic transistor-ladder approximation.

| Quantity | 3-pole | 7-pole | Grade |
|---|---|---|---|
| Asymptotic slope | 18 dB/oct | 42 dB/oct | [M] (manual quotes 18 / 42 dB) |
| Resonant frequency vs stage cutoff | tan(π/3) = 1.732 × | tan(π/7) = 0.4816 × | [T] |
| Self-oscillation loop gain k_c = 1/cos(π/N)^N | 8.000 | 2.0765 | [T] |
| Stage placement | fc / 1.732 | fc / 0.4816 | design choice: the Cutoff knob = resonant peak in both modes, so the switch stays in tune |

**Why the 7-pole screams:** with seven poles, the 180° point sits *below* the stage
cutoff, and it needs only about 1/4 of the 3-pole loop gain to oscillate. The resonance
sits where the signal is already filtered hard. That gives the thin, piercing peak the
manual warns about ("may be more suitable for sounds with very little high-frequency
content") [M]+[T].

**Resonance scaling** [E]: `loopGain = res × (0.60 + 0.45 × ResMax) × k_c`.
* Res Max = 0 → maximum 0.60 k_c (sweet, never rings).
* Res Max = 1 → maximum **1.05 k_c**: self-oscillation, a near-sine bounded by the input `tanh` [M: "set to self-oscillate by turning Res Max all the way right, producing a sine wave"].

**Bass drop** [T]+[E]: the pass-band gain of the loop is 1/(1+k). We compensate by
`(1 + 0.35 k)` instead of `(1 + k)`. That keeps about −7.5 dB of low-end loss at full
3-pole resonance and about −5 dB in 7-pole mode: the 303 "thinning" without the patch vanishing.

**Pre-filter Gain vs resonance** [M]: the manual says overdriving the filter input makes
the resonance less noticeable. That falls out of the model naturally, because the `tanh`
on the loop input compresses the feedback path when driven.

**Keytracking** [M]+[E]: CV Type Normal adds `CV Amount × (note − C2)/12` octaves
(1:1 at full). Warp inverts the slope, and also bleeds 25 % of Osc B's waveform into the
cutoff. The manual mentions a slight modulation-waveform effect in Warp mode.

**Stability guards:** the stage states are clamped to ±6. The stage cutoff is clamped to
0.42 × fs_os. Any non-finite sample resets the filters and outputs silence for that
sample. `ScopedNoDenormals` is set on the audio thread. `Tests/DspTest.cpp` sweeps
7-pole self-oscillation, full cross-FM and 30 Hz self-oscillation at 44.1/48/96 kHz.

## 3. Waveforms: analog asymmetry

| Feature | Value | Grade |
|---|---|---|
| Shape knob | continuous saw → square crossfade | [M] ("continuously variable") |
| Saw bow (exponential capacitor charge) | `+0.06 × (x² − 1/3)` (zero-mean) | [E] |
| Square duty offset | A +1.2 %, B −0.9 % (mismatched cores) | [E] |
| AC-coupling droop / tilt | 1-pole 7 Hz high-pass at 35 % | [E] |
| Band-limiting | polyBLEP on saw reset, both square edges, and the sub flip-flop | — |
| Sub oscillators | flip-flop divider (true −1 oct square, phase-locked) | [M] |

## 4. Envelope & slide physics

All decays are exponential (an RC discharge). The knob value is the time to **−60 dB**.

| Envelope | Range | Behaviour | Grade |
|---|---|---|---|
| Amp: Accent Decay | 8 – 1500 ms | Accented notes use **Accent Decay only** | [M] behaviour, [E] range |
| Amp: Main Decay | 8 – 3000 ms | Normal notes decay over **Accent Decay + Main Decay** | [M] "sum of the accent decay and the envelope decay" |
| Amp: shape | Env / Gate | Gate = 1.5 ms smoothed on/off | [M] |
| Amp: gate-off release (Env mode) | 10 ms | Declick | [E] |
| Amp: attack | 0.7 ms τ | Declick | [E] |
| Filter env decay | 30 – 3000 ms | On accented notes it jumps to the **shortest** decay (30 ms) | [M] behaviour |
| VCO-B pitch env decay | 2 – 2000 ms | Sweeps Osc B pitch by 0–48 st (laser / zap) | [M] behaviour, [E] range |
| Glide (slide) | 2 – 800 ms | RC in the pitch-CV domain (exponential approach in semitones), knob = ~95 % arrival (3 τ); default 60 ms ≈ 303 | [M] behaviour, [E] curve |

Slide semantics: a slide flag on step *n* holds the gate into step *n+1*, which glides
without retriggering any envelope (303 convention). Over MIDI, overlapping notes slide.

## 5. Smart Accent stacking

The accent circuit is modelled as a capacitor fed by the filter envelope on accented notes only:

```
drive  = accented ? filterEnv × FilterAccent : 0
charge : τ = 15 ms  (when drive > cap)
dischg : τ = 220 ms (when drive < cap)          [E]
cutoff += cap × 3 oct
VCA    ×= 1 + AmpAccent × 1.8 (+9.1 dB) + 0.25 × cap
envMod ×= 1 + 0.5 × FilterAccent  (accented notes)
```

Discharge is ~15× slower than charge. At 16ths and ≥ 110 BPM, consecutive accents start
before the capacitor empties, so filter energy and loudness **ratchet upward** over an
accent run. This is the "wow" stacking players expect. On accented notes, Amp decay
shortens (Accent Decay only) and filter decay drops to its minimum [M].

## 6. FM / hard-sync scaling

* **Exponential FM**, B→A and A→B: `f = f0 · 2^(depth · 5 oct · wave)`, depth = knob². The
  777's oscillators are 1 V/oct VCOs and its cross-mod drives the expo pitch input, so
  exponential (not through-zero linear) FM is authentic [T]+[M]. It causes pitch drift
  at heavy settings, which is part of the character. The modulator wave uses its own
  Shape control, as on the panel.
* **Hard sync A→B** (software addition): phase reset on A's wrap, sub-sample accurate
  phase. The sync edge is not BLEP-corrected in v0.1; it relies on 4× oversampling.
  Add a BLAMP/BLEP sync correction in v0.2.
* **Aliasing bounds:** the whole voice runs at 4× (176.4 / 192 / 384 kHz). Oscillator
  frequency is clamped to min(20 kHz, 0.4·fs_os), so polyBLEP stays valid under full FM.
  The decimator is JUCE's half-band equiripple FIR, cascaded ×2.

## 7. Gain staging & overdrive

| Stage | Curve | Grade |
|---|---|---|
| Mixer | 0.6 × Σ sources × Gain (0–24 dB) → soft knee: linear to 0.8, `tanh` above, ceiling 1.0 | [E] |
| Bass response | Normal: −0.35 × LP120 (thinner, "nasal"); Boost: +0.7 × LP120 (≈ +4.6 dB shelf) | [M] behaviour, [E] amounts |
| OD Normal | asymmetric diode: `x>0 ? tanh(dx) : 0.85·tanh(0.7dx)`; d = 1 + 40·amt². The asymmetry gives even harmonics | [E] |
| OD Phase | sine fold `0.9·sin(0.9dx)`: softer, phasey, never harsh, with a "very thin to warm" range | [M] description, [E] curve |
| Output | 2-pole TPT HPF (10 Hz – 2 kHz), 5 Hz DC blocker, Volume (−48…+6 dB), hard ceiling ±4 | — |

All switch-type controls (Slope, Bass, Gain Type, Amp Shape) crossfade over 30 ms.
Continuous controls are linearly smoothed over 12 ms (cutoff in the octave domain).

## 8. Latency

Reported latency = `round(Oversampling::getLatencyInSamples())`, using the integer-latency
option, so the host's plugin delay compensation is exact.

## v0.1.2 additions

### Demo-audio measurements (grade [D]: measured from the 777 demo recordings)
Measured from the FR-777 demo tracks on the mod page, decoded to WAV and analysed with
short-window RMS and spectral centroid. They are mastered mixes, so treat these numbers
as shape targets, not absolutes.

| Observation | Value | Used for |
|---|---|---|
| Short gated notes: level drop after attack | ~12 dB at 40–55 ms, then a smooth fade (no cliff) | Blip decay range, `minReleaseT60` |
| Long notes: fall time | ~700 ms to -24 dB (exponential, tau ~260 ms) | Creamy Blip decay settings |
| Brightness sweep | centroid ~1.8 kHz → ~1.1 kHz over ~150 ms | filter-envelope decay, `accFltDecay` default |
| Mastered peak / crest | ~-1 dBFS peak, ~15 dB crest | raw synth target ≤ -6 dBFS before mastering |

### New constants (`namespace cal` in `Voice.cpp`)

| Constant | Value | Grade | Notes |
|---|---|---|---|
| `classicVcaT60` | 3.6 s | [E] | 303 mode: slow VCA sag while gated |
| `minReleaseT60` | 14 ms | [D][E] | Smallest gate-off tail: smooth, never a cliff |
| `fenvAttackS` | 0.9 ms | [E] | Slewed filter-envelope attack (removes click) |
| `accentChargeS` / `accentChargeRes` | 12 ms + 85 ms·res | [E] | Accent capacitor charge time grows with resonance |
| `accentDischS` | 220 ms | [E] | Accent capacitor discharge; consecutive accents stack |
| `envPlusMul` | 1.47 | [T] | 220k / 150k |
| `accPlusMul` | 2.1 | [T] | 100k / 47k |
| `resMakeup` | 0.9 | [E] | Output make-up `1 + 0.9·res` (was up to +11 dB) |
| `squarePwTrack` | 0.022 | [E] | Square pulse width narrows with pitch |
| `rubberMaxS` | 45 ms | [E] | Rubberduck slew, scaled by `(1 - 0.75·envAmount)` |

### v0.1.3 changes

| Constant | v0.1.2 | v0.1.3 | Why |
|---|---|---|---|
| `fenvAttackS` | 0.9 ms | 0.25 ms | filter open in about 1 ms, so the hit is not late |
| `accentChargeS` / `accentChargeRes` | 12 ms + 85 ms x res | 3 ms + 70 ms x res | accents hit first, then swell |
| amp attack | 0.7 / 1.5 ms tau | `amp_attack` knob, 1 ms to full level | same attack in Env and Gate shapes |

All grade [E]. The oscillator phase restarts on each plucked note (`osc_retrig`): with free-running
phase a 55 Hz note could start anywhere in an 18 ms cycle. `PhotonDspTest` measures both.

Latency is now measured with an impulse through the decimator only, because the voice writes
directly into the oversampled buffer and the up-sampling filters are never used.

### v0.1.4 stereo (all grade [E])

| Constant | Value | Why |
|---|---|---|
| Spread detune | +/-6 cents at 100 % | wide without sounding out of tune |
| Spread cutoff offset | +/-0.16 octave | the sides open at slightly different moments |
| Spread start phase | 0.09 cycle on the right | short plucks are wide from the first cycle |
| Side high-pass | 65 Hz, 12 dB/oct (plus the output one below) | the two voices never beat in the low bass |
| Phaser L/R LFO offset | 0.35 cycle | notches move across the field |
| Chorus wet crossover / gain | 110 Hz / 0.85, side +4 dB (was 180 Hz / 0.6) | an acid bass has little above 200 Hz to widen |
| Output side high-pass | 75 Hz, 12 dB/oct | low bass stays centred whatever the effects do |
| Width side | 1.0 above 150 Hz, 12 dB/oct, all-pass 60 Hz + 0.3 ms (was 0.35 above 220 Hz, 0.9 ms) | same reason; the delay alone made one side up to 6.7 dB louder on some notes, now about 2.5 dB at worst |

`Tests/StereoTest.cpp` measures side level, balance, mono fold-down and bass centring for each.

### Headroom policy
Photon behaves like a hardware instrument: factory presets peak at or below **-6 dBFS** at
0 dB Output Boost (enforced by `PhotonPresetTest` in CI). The safety limiter ceiling is
-1 dBFS and exists only to catch accidents; presets are not levelled into it. The +6 / +12 dB
boosts are explicit user choices.
