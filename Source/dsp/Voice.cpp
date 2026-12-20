#include "Voice.h"

namespace Photon::dsp
{
// ---- Calibration constants (see docs/DSP_CALIBRATION.md) ------------------
namespace cal
{
    constexpr float sawCurve        = 0.06f;   // exponential-charge bow of the analog ramp
    constexpr float squareAsymA     = 0.012f;  // duty-cycle offset of the "hollow" square
    constexpr float squareAsymB     = -0.009f; // cores are never perfectly matched
    constexpr float droopHz         = 7.f;     // AC-coupling sag (square tilt)
    constexpr float droopAmount     = 0.35f;
    constexpr float fmOctaves       = 5.f;     // exponential FM depth at full knob
    constexpr float fltOscBOctaves  = 4.f;     // osc B -> cutoff depth at full knob
    constexpr float accentOctaves   = 3.f;     // accent capacitor -> cutoff, full charge
    constexpr float accentChargeS   = 0.015f;  // accent RC charge time constant
    constexpr float accentDischS    = 0.22f;   // ...discharge (slower -> consecutive accents stack)
    constexpr float accentEnvBoost  = 0.5f;    // extra env-mod depth on accented steps
    constexpr float accentFilterT60 = 0.030f;  // manual: accent forces the shortest filter decay
    constexpr float vcaAccentMax    = 1.8f;    // +9.1 dB VCA punch at full Amp Accent
    constexpr float vcaStack        = 0.25f;   // extra VCA from accumulated accent charge
    constexpr float resBase         = 0.60f;   // Res Max at 0 -> loop gain 0.60 * k_crit
    constexpr float resSpan         = 0.45f;   // Res Max at 1 -> 1.05 * k_crit (self-oscillation)
    constexpr float bassComp        = 0.35f;   // partial resonance pass-band compensation
    constexpr float knee            = 0.8f;    // pre-filter mixer soft-clip knee
    constexpr float vcaAttackS      = 0.0007f; // declick attack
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
                     &sSubA, &sSubB, &sNoise, &sShapeA, &sShapeB, &sHpfOct })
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
    ampRel   = decayMul (std::max (0.005f, p.releaseMs * 0.001f), fs);
    gateCoef = tauCoef (0.0015f, fs);
    driftCoef = tauCoef (cal::driftTauS, fs);
    reset();
}

void Voice::reset()
{
    phA = phB = 0.f; lastA = lastB = 0.f; subStateA = subStateB = 1.f;
    droopA.reset(); droopB.reset(); bassLP.reset(); hpf.reset(); dc.reset();
    lp3.reset(); lp7.reset();
    ampEnv = gateEnv = fEnv = pEnv = accentCap = vcaAccent = vcaAccentSm = 0.f;
    driftA = driftB = driftTgtA = driftTgtB = 0.f; driftCountdown = 0;
    gate = accented = attacking = gliding = false;
    accentScale = 1.f;

    setParams (p);
    for (auto* s : { &sCutOct, &sRes, &sGain, &sFmBA, &sFmAB, &sFmB, &sOd, &sVol, &sLvlA, &sLvlB,
                     &sSubA, &sSubB, &sNoise, &sShapeA, &sShapeB, &sSlope, &sHpfOct, &sBass, &sPhase, &sAmpGate })
        s->snap (s->target);
    refreshCoefficients();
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
    ampRel    = decayMul (std::max (0.005f, p.releaseMs * 0.001f), fs);
    if (! accented) fEnvMul = decayMul (p.fenvDecayMs * 0.001f, fs);
    // Manual: accented notes use Accent Decay only; normal notes Accent + Main decay.
    ampMul = decayMul ((accented ? p.accDecayMs : p.accDecayMs + p.mainDecayMs) * 0.001f, fs);
}

void Voice::refreshCoefficients() noexcept
{
    hpf.set (std::exp2 (sHpfOct.cur), fs);
}

void Voice::noteOn (int note, bool accent, bool slide, float accentAmt) noexcept
{
    targetNote  = (float) note;
    accented    = accent;
    accentScale = std::clamp (accentAmt, 0.f, 1.f);
    vcaAccent   = accent ? p.ampAccent * cal::vcaAccentMax * accentScale : 0.f;

    if (slide && gate)
    {
        gliding = true;                          // legato: no envelope retrigger
    }
    else
    {
        gliding = false;
        curNote = targetNote;
        fEnv = 1.f;
        pEnv = 1.f;
        attacking = true;
    }

    fEnvMul = accent ? decayMul (cal::accentFilterT60, fs) : decayMul (p.fenvDecayMs * 0.001f, fs);
    ampMul  = decayMul ((accent ? p.accDecayMs : p.accDecayMs + p.mainDecayMs) * 0.001f, fs);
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

        float a = oscWave (phA, incA, shapeA, cal::squareAsymA);
        float b = oscWave (phB, incB, shapeB, cal::squareAsymB);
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
            if (p.sync) phB = phA * (incB / incA);   // hard sync A -> B (edge softened by 4x OS)
        }
        phB += incB;
        if (phB >= 1.f) { phB -= 1.f; subStateB = -subStateB; }

        // ---- pre-filter mixer with soft knee ----------------------------------
        float mix = a * sLvlA.next() + 0.8f * subA * sSubA.next()
                  + b * sLvlB.next() + 0.8f * subB * sSubB.next()
                  + 0.7f * rng.bipolar() * sNoise.next();
        mix = softKnee (0.6f * mix * dbToGain (sGain.next()));

        // ---- envelopes & accent capacitor --------------------------------------
        fEnv *= fEnvMul;
        const float accDrive = accented ? fEnv * p.fltAccent * accentScale : 0.f;
        accentCap += (accDrive - accentCap) * (accDrive > accentCap ? accChg : accDis);

        // ---- filter cutoff (octave domain) --------------------------------------
        float cutOct = sCutOct.next()
                     + p.fenvAmtOct * fEnv * (accented ? 1.f + cal::accentEnvBoost * p.fltAccent : 1.f)
                     + accentCap * cal::accentOctaves
                     + sFmB.next() * cal::fltOscBOctaves * modWave (phB, p.fmShapeB)
                     + (p.lfoDest == 0 ? lfo * p.lfoAmt * 3.f : 0.f);

        const float keyOct = (curNote - 48.f) / 12.f;
        if (p.cvType == 1)      cutOct += p.cvAmt * keyOct;
        else if (p.cvType == 2) cutOct += -p.cvAmt * keyOct + 0.25f * p.cvAmt * lastB;

        const float fc = std::clamp (std::exp2 (cutOct), 20.f, maxHz);
        lastFc = fc;

        const float res = sRes.next();
        const float y3 = lp3.process (mix, fc, res, fs, cal::bassComp);
        const float y7 = lp7.process (mix, fc, res, fs, cal::bassComp);
        const float xf = sSlope.next();
        float y = y3 + xf * (y7 - y3);

        // ---- bass response ----------------------------------------------------
        y += sBass.next() * bassLP.process (y);

        // ---- post-filter overdrive (asymmetric diode / phase-fold) ------------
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
        gateEnv += ((gate ? 1.f : 0.f) - gateEnv) * gateCoef;
        vcaAccentSm += (vcaAccent - vcaAccentSm) * gateCoef;

        const float env = ampEnv + sAmpGate.next() * (gateEnv - ampEnv);
        y *= env * (1.f + vcaAccentSm + cal::vcaStack * accentCap);

        // ---- output stage: HPF, DC block, volume, guards ---------------------------
        sHpfOct.next();
        y = hpf.process (y);
        y = dc.process (y) * sVol.next();

        if (! isSane (y) || ! lp3.sane() || ! lp7.sane())
        {
            lp3.reset(); lp7.reset(); hpf.reset(); dc.reset(); bassLP.reset();
            y = 0.f;
        }
        out[i] = std::clamp (y, -4.f, 4.f);
    }
}
} // namespace Photon::dsp
