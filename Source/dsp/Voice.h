#pragma once
#include "DspCore.h"
#include "Effects.h"

namespace Photon::dsp
{
/** Plain snapshot of every sound parameter, filled once per sub-block by the
    processor from APVTS atomics. No strings, no allocation. */
struct VoiceParams
{
    // oscillators
    bool  oscAFixed = false, oscBFixed = false, sync = false;
    float oscAPitch = 0, oscAFine = 0, oscAShape = 0, oscALevel = 0.85f, oscASub = 0;
    float oscBPitch = 0, oscBFine = 0, oscBShape = 0, oscBLevel = 0, oscBSub = 0;
    float noise = 0;
    // pitch mod
    float pmShapeBA = 0, pmAmtBA = 0, pmShapeAB = 0, pmAmtAB = 0, pmDecayMs = 60, pmEnvSt = 0;
    float glideMs = 60;
    // filter
    float gainDb = 0, cutoffHz = 500, res = 0.6f, resMax = 0.85f, fltAccent = 0.5f, hpfHz = 10;
    int   slope = 0;                        // 0 = 3-pole, 1 = 7-pole
    int   cvType = 1;                       // 0 off, 1 normal, 2 warp
    float cvAmt = 0.35f, fmShapeB = 0, fmAmtB = 0, fenvDecayMs = 300, fenvAmtOct = 2.5f;
    // amp
    float accDecayMs = 120, mainDecayMs = 260, overdrive = 0, ampAccent = 0.5f, volumeDb = -6;
    float releaseMs = 10, drift = 0;
    bool  gateMode = false, bassBoost = false, phaseOd = false;
    // lfo (value is computed by the processor, tempo-locked)
    int   lfoDest = 0; float lfoAmt = 0;
    // v0.1.2: envelope character, accent filter decay and the classic 777 / 303 mods
    int   envMode = 0;                      // 0 = 303 Classic (VCA holds while gated), 1 = 777 Blip
    float accFltDecayMs = 200;              // filter-env decay on accented notes (303: ~200 ms)
    float preDrive = 0;                     // "Devilfish" pre-filter overdrive
    float rubber = 0;                       // "Rubberduck": slew on the env-mod CV
    bool  envPlus = false, accPlus = false; // Env Mod+ (R131 220k->150k), Accent+ (R130 100k->47k)
    bool  zeroGlide = false;                // slides become legato jumps (no glide, no retrigger)
    bool  manAccent = false, manSlide = false;
    // v0.1.3: full amp / filter envelope control
    float attackMs = 1.f;                   // time for the VCA to open fully
    float ampSustain = 1.f;                 // level held after the decay (303 / Gate: 1 = as v0.1.2)
    float fltSustain = 0.f;                 // filter envelope sustain
    float envCurve = 0.f;                   // -1 snappy ... 0 exponential ... +1 round
    bool  phaseReset = true;                // oscillators restart with every plucked note
    PedalParams pedal;
    // v0.1.4: how this side of a stereo pair differs from the other (all 0 = mono)
    float detuneCt = 0.f, cutShiftOct = 0.f, startPhase = 0.f;
    bool operator== (const VoiceParams&) const = default;
};

/** Monophonic acid voice. Runs entirely at the oversampled rate. */
class Voice
{
public:
    void prepare (double oversampledRate);
    void reset();

    void setParams (const VoiceParams& p) noexcept;       // updates smoother targets
    /** Own noise and drift, so a copied voice is not a carbon copy of the first. */
    void decorrelate() noexcept { rng.s ^= 0x5BD1E995u; if (rng.s == 0) rng.s = 1; }
    void setLfo (float bipolar) noexcept { lfo = bipolar; }

    /** note: MIDI note number (already transposed). slide: legato glide, no retrigger.
        accentAmt scales the accent (humanisation); 1 = full. */
    void noteOn (int note, bool accent, bool slide, float accentAmt = 1.f) noexcept;
    void noteOff() noexcept;
    bool isGateOn() const noexcept { return gate; }
    /** True once the note has fully died away: render() then only writes silence. */
    bool isIdle() const noexcept { return idle; }

    /** Overwrites `out` with numSamples of mono audio at the oversampled rate. */
    void render (float* out, int numSamples) noexcept;

    /** Live values for the OLED (read by the UI via atomics in the processor). */
    float getCurrentCutoffHz() const noexcept { return lastFc; }
    float getAccentCharge()   const noexcept  { return accentCap; }

private:
    float oscWave (float phase, float inc, float shape, float asym) const noexcept;
    void  refreshCoefficients() noexcept;
    void  applyParams() noexcept;
    void  renderIdle (float* out, int n) noexcept;
    float shaped (float e) const noexcept { return e * (1.f + p.envCurve * (1.f - e)); }

    VoiceParams p;
    float fs = 176400.f;

    // smoothed controls (octave / dB / linear domains)
    Smooth sCutOct, sRes, sGain, sFmBA, sFmAB, sFmB, sOd, sVol, sLvlA, sLvlB, sSubA, sSubB, sNoise,
           sShapeA, sShapeB, sSlope, sHpfOct, sBass, sPhase, sPre;

    // v0.1.2 envelope / mod state
    bool  fAttacking = false;
    float fAtk = 0.f, rubberState = 0.f, rubberCoef = 1.f;
    float ampRelFloor = 1.f;

    // oscillator state
    float phA = 0.f, phB = 0.f, lastA = 0.f, lastB = 0.f;
    float subStateA = 1.f, subStateB = 1.f;
    OnePoleLP droopA, droopB;              // models AC-coupling sag of the analog cores

    // pitch / glide
    float curNote = 48.f, targetNote = 48.f, glideCoef = 1.f;
    bool  gliding = false;

    // envelopes
    float ampEnv = 0.f, ampMul = 1.f, ampAtk = 0.f, ampRel = 1.f, accCoef = 0.f, susCoef = 0.f;
    float ampDec = 0.f, ampDroop = 1.f, droopMul = 1.f, ampSus = 1.f;   // decay part, 303 sag, sustain level
    bool  attacking = false;
    float vcaAccentSm = 0.f;
    float fEnv = 0.f, fEnvMul = 1.f, fDec = 0.f, fSus = 0.f;
    float pEnv = 0.f, pEnvMul = 1.f;
    bool  gate = false, accented = false;
    float accentScale = 1.f;
    float accentCap = 0.f, accChg = 0.f, accDis = 0.f;

    // analog drift: slow random walk per oscillator (cents)
    float driftA = 0.f, driftB = 0.f, driftTgtA = 0.f, driftTgtB = 0.f, driftCoef = 0.f;
    int   driftCountdown = 0;
    float vcaAccent = 0.f;

    // filter + post
    ZdfCascade<3> lp3;
    ZdfCascade<7> lp7;
    Pedal pedal;
    OnePoleLP bassLP;
    SvfHP hpf;
    DcBlocker dc;
    Rng rng;
    float lfo = 0.f, lastFc = 500.f;
    int   coefCountdown = 0;

    // work that can be skipped
    bool  oscBActive = true, used3 = true, used7 = true, idle = false;
    float gainLin = 1.f, hpfOctDone = -1.f, resDone = -1.f, blockPeak = 0.f;
};
} // namespace Photon::dsp
