#include "Voice.h"

namespace Photon::dsp
{
// ---- Calibration constants (see docs/DSP_CALIBRATION.md) ------------------
namespace cal
{
    constexpr float sawCurve        = 0.06f;   // exponential-charge bow of the analog ramp
    constexpr float squareAsymA     = 0.012f;  // duty-cycle offset of the "hollow" square
    constexpr float squareAsymB     = -0.009f; // cores are never perfectly matched
    constexpr float squarePwTrack   = 0.022f;  // 303-style: pulse narrows slightly as pitch rises
    constexpr float droopHz         = 7.f;     // AC-coupling sag (square tilt)
    constexpr float droopAmount     = 0.35f;
    constexpr float fmOctaves       = 5.f;     // exponential FM depth at full knob
    constexpr float fltOscBOctaves  = 4.f;     // osc B -> cutoff depth at full knob
    constexpr float accentOctaves   = 3.f;     // accent capacitor -> cutoff, full charge
    constexpr float accentChargeS   = 0.012f;  // accent sweep RC charge at zero resonance ...
    constexpr float accentChargeRes = 0.085f;  // ... plus this much at full resonance (303: the
                                               //     resonance pot also sets the sweep smoothing)
    constexpr float accentDischS    = 0.22f;   // discharge (slower -> consecutive accents stack)
    constexpr float accentEnvBoost  = 0.5f;    // extra env-mod depth on accented steps
    constexpr float envPlusMul      = 1.47f;   // Env Mod+  (R131 220k -> 150k)
    constexpr float accPlusMul      = 2.1f;    // Accent+   (R130 100k -> 47k)
    constexpr float vcaAccentMax    = 1.8f;    // +9.1 dB VCA punch at full Amp Accent
    constexpr float vcaStack        = 0.25f;   // extra VCA from accumulated accent charge
    constexpr float resBase         = 0.60f;   // Res Max at 0 -> loop gain 0.60 * k_crit
    constexpr float resSpan         = 0.45f;   // Res Max at 1 -> 1.05 * k_crit (self-oscillation)
    constexpr float resMakeup       = 0.9f;    // pass-band compensation per unit normalised loop gain
    constexpr float knee            = 0.8f;    // pre-filter mixer soft-clip knee
    constexpr float vcaAttackS      = 0.0007f; // declick attack
    constexpr float fenvAttackS     = 0.0009f; // filter-env attack slew (no cutoff steps / clicks)
    constexpr float classicVcaT60   = 3.6f;    // 303: VCA decays slowly and is cut by the gate
    constexpr float minReleaseT60   = 0.014f;  // minimum exponential tail after gate-off
    constexpr float rubberMaxS      = 0.045f;  // Rubberduck slew at full knob, env amount at minimum
    constexpr float driftCents      = 9.f;     // full-scale analog drift (per oscillator, +/-)
    constexpr float driftTauS       = 0.6f;    // random-walk smoothing
    constexpr float driftHoldS      = 0.35f;   // new drift target every ~0.35 s
}

static float modWave (float ph, float shape) noexcept
{
    const float saw = 2.f * ph - 1.f;
    const float sq  = ph < 0.5f ? 1.f : -1.f;
    return saw + shape * (sq - saw);
}

static float softKnee (float x) noexcept
{
    const float a = std::abs (x);
    if (a <= cal::knee) return x;
    const float over = (a - cal::knee) / (1.f - cal::knee);
    return std::copysign (cal::knee + (1.f - cal::knee) * fastTanh (over), x);
}

void Voice::prepare (double rate)
{
    fs = (float) rate;
    const int fast = (int) (0.012f * fs), slow = (int) (0.030f * fs);
    for (auto* s : { &sCutOct, &sRes, &sGain, &sFmBA, &sFmAB, &sFmB, &sOd, &sVol, &sLvlA, &sLvlB,
                     &sSubA, &sSubB, &sNoise, &sShapeA, &sShapeB, &sHpfOct, &sPre })
        s->setLength (fast);
    for (auto* s : { &sSlope, &sBass, &sPhase, &sAmpGate })
        s->setLength (slow);

    droopA.setCutoff (cal::droopHz, fs);
    droopB.setCutoff (cal::droopHz, fs);
    bassLP.setCutoff (120.f, fs);
    dc.prepare (5.f, fs);
    accChg   = tauCoef (cal::accentChargeS, fs);
    accDis   = tauCoef (cal::accentDischS, fs);
    ampAtk   = tauCoef (cal::vcaAttackS, fs);
    fAtk     = tauCoef (cal::fenvAttackS, fs);
    ampRelFloor = decayMul (cal::minReleaseT60, fs);
    ampRel   = std::max (ampRelFloor, decayMul (p.releaseMs * 0.001f, fs));
    gateCoef = tauCoef (0.0015f, fs);
    driftCoef = tauCoef (cal::driftTauS, fs);
    reset();
}

void Voice::reset()
{
    phA = phB = 0.f; lastA = lastB = 0.f; subStateA = subStateB = 1.f;
    droopA.reset(); droopB.reset(); bassLP.reset(); hpf.reset(); dc.reset();
    lp3.reset(); lp7.reset();
    ampEnv = gateEnv = fEnv = pEnv = accentCap = vcaAccent = vcaAccentSm = rubberState = 0.f;
    driftA = driftB = driftTgtA = driftTgtB = 0.f; driftCountdown = 0;
    gate = accented = attacking = fAttacking = gliding = false;
    accentScale = 1.f;

    setParams (p);
    for (auto* s : { &sCutOct, &sRes, &sGain, &sFmBA, &sFmAB, &sFmB, &sOd, &sVol, &sLvlA, &sLvlB,
                     &sSubA, &sSubB, &sNoise, &sShapeA, &sShapeB, &sSlope, &sHpfOct, &sBass, &sPhase, &sAmpGate, &sPre })
        s->snap (s->target);
    refreshCoefficients();
}

/** VCA decay per note: 303 Classic holds (slow fixed decay, the gate ends the note);
    777 Blip uses the Accent/Main decay knobs. Accented blips are no longer choked down
    to the Accent Decay alone: they keep half of the Main Decay as well. */
static float ampDecayT60 (const VoiceParams& p, bool accent) noexcept
{
    if (p.envMode == 0) return cal::classicVcaT60;
    return (accent ? p.accDecayMs + 0.5f * p.mainDecayMs : p.accDecayMs + p.mainDecayMs) * 0.001f;
}

void Voice::setParams (const VoiceParams& np) noexcept
{
    p = np;
    sCutOct.set (std::log2 (std::max (20.f, p.cutoffHz)));
    sRes.set (p.res * (cal::resBase + cal::resSpan * p.resMax));
    sGain.set (p.gainDb);
    sFmBA.set (p.pmAmtBA * p.pmAmtBA);
    sFmAB.set (p.pmAmtAB * p.pmAmtAB);
    sFmB.set (p.fmAmtB * p.fmAmtB);
    sOd.set (p.overdrive);
    sPre.set (p.preDrive);
    sVol.set (dbToGain (p.volumeDb));
    sLvlA.set (p.oscALevel); sLvlB.set (p.oscBLevel);
    sSubA.set (p.oscASub);   sSubB.set (p.oscBSub);
    sNoise.set (p.noise);
    sShapeA.set (p.oscAShape); sShapeB.set (p.oscBShape);
    sSlope.set (p.slope == 1 ? 1.f : 0.f);
    sHpfOct.set (std::log2 (std::max (10.f, p.hpfHz)));
    sBass.set (p.bassBoost ? 0.7f : -0.35f);
    sPhase.set (p.phaseOd ? 1.f : 0.f);
    sAmpGate.set (p.gateMode ? 1.f : 0.f);

    // RC glide: the knob is the ~95 % arrival time (3 time constants).
    glideCoef = tauCoef (p.glideMs * 0.001f / 3.f, fs);
    pEnvMul   = decayMul (p.pmDecayMs * 0.001f, fs);
    ampRel    = std::max (ampRelFloor, decayMul (p.releaseMs * 0.001f, fs));
    fEnvMul   = decayMul ((accented ? p.accFltDecayMs : p.fenvDecayMs) * 0.001f, fs);
    ampMul    = decayMul (ampDecayT60 (p, accented), fs);
}

void Voice::refreshCoefficients() noexcept
{
    hpf.set (std::exp2 (sHpfOct.cur), fs);

    // 303 accent sweep: the resonance pot is ganged with the accent smoothing, so at high
    // resonance consecutive accents swell ("wow") instead of snapping.
    const float resN = std::clamp (sRes.cur, 0.f, 1.05f);
    accChg = tauCoef (cal::accentChargeS + cal::accentChargeRes * resN, fs);

    // Rubberduck: a capacitor on the ENV MOD wiper. Its slew is longest with the env-mod
    // pot low (high source resistance) and fades as the pot is turned up.
    const float envN = std::clamp (p.fenvAmtOct / 6.f, 0.f, 1.f);
    rubberCoef = p.rubber > 0.f ? tauCoef (0.0002f + p.rubber * cal::rubberMaxS * (1.f - 0.75f * envN), fs) : 1.f;
}

void Voice::noteOn (int note, bool accent, bool slide, float accentAmt) noexcept
{
    accent = accent || p.manAccent;                // MANUAL ACCENT button (held)
    slide  = slide  || p.manSlide;                 // MANUAL SLIDE button (held)

    targetNote  = (float) note;
    accented    = accent;
    accentScale = std::clamp (accentAmt, 0.f, 1.f);
    vcaAccent   = accent ? p.ampAccent * cal::vcaAccentMax * accentScale : 0.f;

    if (slide && gate)
    {
        // Legato: envelopes and the accent capacitor carry on untouched, so a slid or
        // overlapping line keeps screaming instead of re-plucking every step.
        gliding = ! p.zeroGlide;
        if (p.zeroGlide) curNote = targetNote;     // ZERO GLIDE: legato jump, 100 % gate
    }
    else
    {
        gliding = false;
        curNote = targetNote;
        fAttacking = true;                         // fast slewed attack, then exponential RC decay
        pEnv = 1.f;
        attacking = true;
    }

    fEnvMul = decayMul ((accent ? p.accFltDecayMs : p.fenvDecayMs) * 0.001f, fs);
    ampMul  = decayMul (ampDecayT60 (p, accent), fs);
    gate = true;
}

void Voice::noteOff() noexcept { gate = false; }

float Voice::oscWave (float ph, float inc, float shape, float asym) const noexcept
{
    // Analog-style ramp: naive saw + bow, band-limited at the reset.
    const float naive = 2.f * ph - 1.f;
    float saw = naive + cal::sawCurve * (naive * naive - (1.f / 3.f));
    saw -= polyBlep (ph, inc);

    // Slightly asymmetric square, band-limited on both edges.
    const float duty = 0.5f + asym;
    float sq = ph < duty ? 1.f : -1.f;
    sq += polyBlep (ph, inc);
    float t2 = ph - duty; if (t2 < 0.f) t2 += 1.f;
    sq -= polyBlep (t2, inc);

    return saw + shape * (sq - saw);
}

void Voice::render (float* out, int n) noexcept
{
    const float maxHz = std::min (20000.f, 0.4f * fs);

    for (int i = 0; i < n; ++i)
    {
        if (--coefCountdown <= 0) { refreshCoefficients(); coefCountdown = 16; }

        // ---- pitch ----------------------------------------------------------
        if (gliding) curNote += (targetNote - curNote) * glideCoef;
        pEnv *= pEnvMul;

        const float lfoPitch = p.lfoDest == 1 ? lfo * p.lfoAmt * 12.f : 0.f;
        const float lfoShape = p.lfoDest == 2 ? lfo * p.lfoAmt * 0.5f : 0.f;

        // analog drift: independent slow random walks (cheap, allocation-free)
        if (p.drift > 0.f)
        {
            if (--driftCountdown <= 0)
            {
                driftCountdown = (int) (cal::driftHoldS * fs * (0.6f + 0.8f * std::abs (rng.bipolar())));
                driftTgtA = rng.bipolar();
                driftTgtB = rng.bipolar();
            }
            driftA += (driftTgtA - driftA) * driftCoef;
            driftB += (driftTgtB - driftB) * driftCoef;
        }
        const float dScale = p.drift * cal::driftCents * 0.01f;

        const float noteA = (p.oscAFixed ? 48.f : curNote) + p.oscAPitch + p.oscAFine * 0.01f + lfoPitch + driftA * dScale;
        const float noteB = (p.oscBFixed ? 48.f : curNote) + p.oscBPitch + p.oscBFine * 0.01f + lfoPitch
                          + pEnv * p.pmEnvSt + driftB * dScale;

        // Exponential (1 V/oct-style) cross-modulation, using last sample's phases.
        float fA = 440.f * std::exp2 ((noteA - 69.f) / 12.f + sFmBA.next() * cal::fmOctaves * modWave (phB, p.pmShapeBA));
        float fB = 440.f * std::exp2 ((noteB - 69.f) / 12.f + sFmAB.next() * cal::fmOctaves * modWave (phA, p.pmShapeAB));
        fA = std::clamp (fA, 0.5f, maxHz);
        fB = std::clamp (fB, 0.5f, maxHz);
        const float incA = fA / fs, incB = fB / fs;

        // ---- oscillators ----------------------------------------------------
        const float shapeA = std::clamp (sShapeA.next() + lfoShape, 0.f, 1.f);
        const float shapeB = std::clamp (sShapeB.next() + lfoShape, 0.f, 1.f);
        const float pwA = cal::squareAsymA - cal::squarePwTrack * std::clamp ((noteA - 48.f) / 36.f, -1.f, 1.f);
        const float pwB = cal::squareAsymB - cal::squarePwTrack * std::clamp ((noteB - 48.f) / 36.f, -1.f, 1.f);

        float a = oscWave (phA, incA, shapeA, pwA);
        float b = oscWave (phB, incB, shapeB, pwB);
        a -= cal::droopAmount * droopA.process (a);
        b -= cal::droopAmount * droopB.process (b);

        auto subBlep = [] (float ph, float inc, float state)
        {
            if (ph < inc)        return state * polyBlep (ph, inc);
            if (ph > 1.f - inc)  return -state * polyBlep (ph, inc);
            return 0.f;
        };
        const float subA = subStateA + subBlep (phA, incA, subStateA);
        const float subB = subStateB + subBlep (phB, incB, subStateB);

        lastA = a; lastB = b;

        phA += incA;
        if (phA >= 1.f)
        {
            phA -= 1.f; subStateA = -subStateA;
            if (p.sync) phB = phA * (incB / incA);   // hard sync A -> B (edge softened by oversampling)
        }
        phB += incB;
        if (phB >= 1.f) { phB -= 1.f; subStateB = -subStateB; }

        // ---- pre-filter mixer, Devilfish pre-drive, soft knee --------------------
        float mix = a * sLvlA.next() + 0.8f * subA * sSubA.next()
                  + b * sLvlB.next() + 0.8f * subB * sSubB.next()
                  + 0.7f * rng.bipolar() * sNoise.next();
        mix *= 0.6f * dbToGain (sGain.next());

        const float pd = sPre.next();
        if (pd > 1.0e-4f)
        {
            // Asymmetric transistor-style clipping into the filter: the saw "bites"
            // and resonance rides on top of a dense, compressed input.
            const float g = 1.f + 12.f * pd * pd;
            const float x = mix * g;
            const float sat = x >= 0.f ? fastTanh (x) : 0.9f * fastTanh (1.1f * x);
            mix += std::min (1.f, pd * 8.f) * (sat * (1.f + 0.6f * pd) - mix);
        }
        mix = softKnee (mix);

        // ---- envelopes & accent capacitor --------------------------------------
        if (fAttacking)
        {
            fEnv += (1.02f - fEnv) * fAtk;
            if (fEnv >= 1.f) { fEnv = 1.f; fAttacking = false; }
        }
        else
        {
            fEnv *= fEnvMul;                         // exponential RC discharge, never a hard cut
        }

        const float accMul = p.accPlus ? cal::accPlusMul : 1.f;
        const float accDrive = accented ? fEnv * p.fltAccent * accentScale : 0.f;
        accentCap += (accDrive - accentCap) * (accDrive > accentCap ? accChg : accDis);

        // ---- filter cutoff (octave domain) --------------------------------------
        const float envCv = p.fenvAmtOct * (p.envPlus ? cal::envPlusMul : 1.f) * fEnv
                          * (accented ? 1.f + cal::accentEnvBoost * p.fltAccent * accMul : 1.f);
        rubberState += (envCv - rubberState) * rubberCoef;

        float cutOct = sCutOct.next()
                     + rubberState
                     + accentCap * cal::accentOctaves * accMul
                     + sFmB.next() * cal::fltOscBOctaves * modWave (phB, p.fmShapeB)
                     + (p.lfoDest == 0 ? lfo * p.lfoAmt * 3.f : 0.f);

        const float keyOct = (curNote - 48.f) / 12.f;
        if (p.cvType == 1)      cutOct += p.cvAmt * keyOct;
        else if (p.cvType == 2) cutOct += -p.cvAmt * keyOct + 0.25f * p.cvAmt * lastB;

        const float fc = std::clamp (std::exp2 (cutOct), 20.f, maxHz);
        lastFc = fc;

        const float res = sRes.next();
        const float y3 = lp3.process (mix, fc, res, fs, cal::resMakeup);
        const float y7 = lp7.process (mix, fc, res, fs, cal::resMakeup);
        const float xf = sSlope.next();
        float y = y3 + xf * (y7 - y3);

        // ---- bass response ----------------------------------------------------
        y += sBass.next() * bassLP.process (y);

        // ---- post-filter overdrive (asymmetric diode / phase-fold), before the VCA --
        const float od = sOd.next();
        const float ph = sPhase.next();
        if (od > 1.0e-4f)
        {
            const float d = 1.f + 40.f * od * od;
            const float x = d * y;
            const float diode = x > 0.f ? fastTanh (x) : 0.85f * fastTanh (0.7f * x);
            const float fold  = std::sin (0.9f * x) * 0.9f;
            const float wet   = (diode + ph * (fold - diode)) * (1.f + 0.5f * od);
            y += std::min (1.f, od * 6.f) * (wet - y);
        }

        // ---- VCA ----------------------------------------------------------------
        if (attacking)
        {
            ampEnv += (1.02f - ampEnv) * ampAtk;
            if (ampEnv >= 1.f) { ampEnv = 1.f; attacking = false; }
        }
        else
        {
            ampEnv *= gate ? ampMul : ampRel;
        }
        // Gate shape: fast rise, but the fall uses the same exponential release tail.
        if (gate) gateEnv += (1.f - gateEnv) * gateCoef;
        else      gateEnv *= ampRel;
        vcaAccentSm += (vcaAccent - vcaAccentSm) * gateCoef;

        const float env = ampEnv + sAmpGate.next() * (gateEnv - ampEnv);
        y *= env * (1.f + vcaAccentSm + cal::vcaStack * accentCap);

        // ---- output stage: HPF, DC block, volume, guards ---------------------------
        sHpfOct.next();
        y = hpf.process (y);
        y = dc.process (y) * sVol.next();

        if (! isSane (y) || ! lp3.sane() || ! lp7.sane() || ! std::isfinite (rubberState))
        {
            lp3.reset(); lp7.reset(); hpf.reset(); dc.reset(); bassLP.reset();
            rubberState = 0.f;
            y = 0.f;
        }
        out[i] = std::clamp (y, -4.f, 4.f);
    }
}
} // namespace Photon::dsp
