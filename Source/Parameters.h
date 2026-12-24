#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// ============================================================================
//  Neptune Photon 333 — parameter IDs.
//  These strings are the contract between VST3, AU and saved sessions.
//  NEVER rename or reorder an ID once released; add new ones only.
//  Layout mirrors the 2026 front panel, left-to-right, top-to-bottom.
// ============================================================================
namespace pid
{
    // --- Row 1: Oscillator A | Accent/Main decay | Amplifier ---------------
    inline constexpr const char* oscACtrl   = "oscA_ctrl";    // Keyed / Fixed (hardware: Internal / CV input)
    inline constexpr const char* oscAPitch  = "oscA_pitch";   // semitones
    inline constexpr const char* oscAFine   = "oscA_fine";    // cents
    inline constexpr const char* oscAShape  = "oscA_shape";   // 0 = saw ... 1 = hollow square
    inline constexpr const char* oscALevel  = "oscA_level";
    inline constexpr const char* oscASub    = "oscA_sub";     // Sub A level (-1 oct square)

    inline constexpr const char* accDecay   = "amp_accDecay"; // ms
    inline constexpr const char* mainDecay  = "amp_mainDecay";// ms
    inline constexpr const char* ampShape   = "amp_shape";    // Envelope / Gate
    inline constexpr const char* bassBoost  = "amp_bass";     // Normal / Boost
    inline constexpr const char* odType     = "amp_odType";   // Normal / Phase
    inline constexpr const char* overdrive  = "amp_overdrive";
    inline constexpr const char* ampAccent  = "amp_accent";   // VCA accent punch
    inline constexpr const char* volume     = "amp_volume";   // dB

    // --- Row 2: Oscillator B | Noise | Filter ------------------------------
    inline constexpr const char* oscBCtrl   = "oscB_ctrl";
    inline constexpr const char* oscBPitch  = "oscB_pitch";
    inline constexpr const char* oscBFine   = "oscB_fine";
    inline constexpr const char* oscBShape  = "oscB_shape";
    inline constexpr const char* oscBLevel  = "oscB_level";
    inline constexpr const char* oscBSub    = "oscB_sub";
    inline constexpr const char* hardSync   = "osc_sync";     // A -> B hard sync

    inline constexpr const char* noiseLevel = "noise_level";

    inline constexpr const char* fltGain    = "flt_gain";     // pre-filter drive, dB
    inline constexpr const char* fltSlope   = "flt_slope";    // 3-pole / 7-pole
    inline constexpr const char* fltCutoff  = "flt_cutoff";   // Hz
    inline constexpr const char* fltRes     = "flt_res";
    inline constexpr const char* fltResMax  = "flt_resMax";
    inline constexpr const char* fltAccent  = "flt_accent";   // accent sweep into cutoff
    inline constexpr const char* hpfCutoff  = "flt_hpf";      // Hz

    // --- Row 3: Glide | Pitch modulation | Filter modulation ---------------
    inline constexpr const char* glideTime  = "glide_time";   // ms (RC time constant)

    inline constexpr const char* pmShapeBA  = "pm_shapeBA";   // shape of B when modulating A
    inline constexpr const char* pmAmtBA    = "pm_amtBA";     // B -> A FM depth
    inline constexpr const char* pmShapeAB  = "pm_shapeAB";
    inline constexpr const char* pmAmtAB    = "pm_amtAB";     // A -> B FM depth
    inline constexpr const char* pmDecay    = "pm_decay";     // VCO-B pitch env decay, ms
    inline constexpr const char* pmEnvAmt   = "pm_envAmt";    // VCO-B pitch env depth, semitones

    inline constexpr const char* fmType     = "fm_type";      // Off / Normal / Warp
    inline constexpr const char* fmCvAmt    = "fm_cvAmt";     // keytracking amount
    inline constexpr const char* fmShapeB   = "fm_shapeB";
    inline constexpr const char* fmAmtB     = "fm_amtB";      // osc B -> cutoff (audio rate)
    inline constexpr const char* fenvDecay  = "fenv_decay";   // ms
    inline constexpr const char* fenvAmt    = "fenv_amt";     // octaves

    // --- Modulation & Display: tempo-synced LFO (software addition) -------
    inline constexpr const char* lfoRate    = "lfo_rate";     // synced division
    inline constexpr const char* lfoShape   = "lfo_shape";    // Tri / Saw / Square / S&H
    inline constexpr const char* lfoDest    = "lfo_dest";     // Cutoff / Pitch / Shape
    inline constexpr const char* lfoAmt     = "lfo_amt";

    // --- Sequencer strip -----------------------------------------------------
    inline constexpr const char* seqRun     = "seq_run";
    inline constexpr const char* seqSync    = "seq_hostSync";
    inline constexpr const char* seqTempo   = "seq_tempo";    // internal BPM
    inline constexpr const char* seqRate    = "seq_rate";     // 1/8 1/16 1/16T 1/32
    inline constexpr const char* seqLength  = "seq_length";   // 1..64
    inline constexpr const char* seqSwing   = "seq_swing";    // 50..75 %
    inline constexpr const char* seqPattern = "seq_pattern";  // 1..16
    inline constexpr const char* seqTrans   = "seq_transpose";// semitones
    inline constexpr const char* seqKeyTrans= "seq_keyTrans"; // MIDI notes transpose running pattern
    inline constexpr const char* remixOn    = "remix_active";
    inline constexpr const char* remixX     = "remix_x";
    inline constexpr const char* remixY     = "remix_y";

    // --- v0.1.1 additions (append-only) -------------------------------------
    inline constexpr const char* oscDrift   = "osc_drift";    // slow analog pitch wander
    inline constexpr const char* ampRelease = "amp_release";  // ms, VCA release after gate-off
    inline constexpr const char* outBoost   = "out_boost";    // 0 dB / +6 dB / +12 dB
    inline constexpr const char* outLimiter = "out_limiter";  // safety ceiling on/off
    inline constexpr const char* outWidth   = "out_width";    // % Haas-safe micro width (mono-sum exact)
    inline constexpr const char* osMode     = "os_mode";      // Eco 2x / HQ 4x
    inline constexpr const char* seqHuman   = "seq_humanize"; // % timing/accent humanisation
    inline constexpr const char* seqChain   = "seq_chain";    // 1..8 consecutive patterns
    inline constexpr const char* rndScale   = "rnd_scale";
    inline constexpr const char* rndRoot    = "rnd_root";
    inline constexpr const char* rndDensity = "rnd_density";

    // --- v0.1.2: envelope character + classic 777/303 mods ---------------------
    inline constexpr const char* envMode     = "env_mode";      // 303 Classic / 777 Blip
    inline constexpr const char* accFltDecay = "acc_fltDecay";  // ms, filter decay on accented notes
    inline constexpr const char* preDrive    = "pre_drive";     // Devilfish pre-filter overdrive
    inline constexpr const char* modRubber   = "mod_rubber";    // Rubberduck env-mod slew
    inline constexpr const char* modEnvPlus  = "mod_envPlus";   // Env Mod+ (x1.47)
    inline constexpr const char* modAccPlus  = "mod_accPlus";   // Accent+ (x2.1)
    inline constexpr const char* modZeroGlide= "mod_zeroGlide"; // slides jump, no glide
    inline constexpr const char* manAccent   = "man_accent";    // momentary manual accent
    inline constexpr const char* manSlide    = "man_slide";     // momentary manual slide

    // --- v0.1.3: envelope control + effects ---------------------------------------
    inline constexpr const char* ampAttack   = "amp_attack";    // ms, time to full level
    inline constexpr const char* ampSustain  = "amp_sustain";   // 0..1 level held after the decay
    inline constexpr const char* fenvSustain = "fenv_sustain";  // 0..1 filter envelope sustain
    inline constexpr const char* envCurve    = "env_curve";     // -1 snappy .. 0 exponential .. +1 round
    inline constexpr const char* oscRetrig   = "osc_retrig";    // oscillators restart on every pluck
    inline constexpr const char* fxBypass    = "fx_bypass";     // master bypass: distortion + chorus + phaser
    inline constexpr const char* distOn      = "fx_distOn";
    inline constexpr const char* distType    = "fx_distType";
    inline constexpr const char* distDrive   = "fx_distDrive";
    inline constexpr const char* distTone    = "fx_distTone";
    inline constexpr const char* distMix     = "fx_distMix";
    inline constexpr const char* distTrim    = "fx_distTrim";   // dB
    inline constexpr const char* chorusOn    = "fx_chOn";
    inline constexpr const char* chorusStyle = "fx_chStyle";
    inline constexpr const char* chorusRate  = "fx_chRate";     // Hz
    inline constexpr const char* chorusDepth = "fx_chDepth";
    inline constexpr const char* chorusMix   = "fx_chMix";
    inline constexpr const char* phaserOn    = "fx_phOn";
    inline constexpr const char* phaserRate  = "fx_phRate";     // Hz
    inline constexpr const char* phaserDepth = "fx_phDepth";
    inline constexpr const char* phaserFb    = "fx_phFeedback";
    inline constexpr const char* phaserMix   = "fx_phMix";

    // --- v0.1.4: stereo ------------------------------------------------------------
    inline constexpr const char* stereoSpread = "stereo_spread"; // 0 % = mono voice, above = a voice per side
    inline constexpr const char* fxTrim       = "fx_trim";       // dB, after phaser + chorus
}

namespace Photon
{
    inline constexpr int kNumPatterns = 16;
    inline constexpr int kMaxSteps    = 64;
    inline constexpr const char* kVersion = "0.1.4";

    /** Scales offered by RND (index = rnd_scale value). Semitone masks. */
    juce::StringArray rndScaleNames();
    const std::vector<int>& rndScaleIntervals (int index);

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Shared display formatter (OLED) — never called on the audio thread.
    juce::String formatParamForDisplay (const juce::RangedAudioParameter& p);
}
