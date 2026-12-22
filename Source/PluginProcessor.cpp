#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include "seq/Syx777.h"
#include "gui/Skins.h"

using namespace Photon;

// Cached raw parameter pointers: the audio thread reads atomics only.
struct PhotonProcessor::RawParams
{
    std::atomic<float>* get (juce::AudioProcessorValueTreeState& s, const char* id)
    {
        auto* p = s.getRawParameterValue (id);
        jassert (p != nullptr);
        return p;
    }
    std::atomic<float> *oscACtrl, *oscAPitch, *oscAFine, *oscAShape, *oscALevel, *oscASub,
                       *accDecay, *mainDecay, *ampShape, *bass, *odType, *overdrive, *ampAccent, *volume,
                       *oscBCtrl, *oscBPitch, *oscBFine, *oscBShape, *oscBLevel, *oscBSub, *sync, *noise,
                       *gain, *slope, *cutoff, *res, *resMax, *fltAccent, *hpf, *glide,
                       *pmShapeBA, *pmAmtBA, *pmShapeAB, *pmAmtAB, *pmDecay, *pmEnv,
                       *fmType, *fmCv, *fmShapeB, *fmAmtB, *fenvDecay, *fenvAmt,
                       *lfoRate, *lfoShape, *lfoDest, *lfoAmt,
                       *run, *hostSync, *tempo, *rate, *length, *swing, *pattern, *trans, *keyTrans,
                       *remixOn, *remixX, *remixY,
                       *drift, *release, *boost, *limiter, *width, *osMode, *human, *chain,
                       *envMode, *accFltDecay, *preDrive, *rubber, *envPlus, *accPlus, *zeroGlide,
                       *manAccent, *manSlide;
};

PhotonProcessor::PhotonProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PHOTON333", Photon::createParameterLayout())
{
    for (auto& c : ccMap) c.store (-1);
    paramList = getParameters();
    cacheParams();
    setCurrentProgram (Photon::kDefaultProgram);
    history.clear();
    startTimerHz (60);
}

PhotonProcessor::~PhotonProcessor() { stopTimer(); }

void PhotonProcessor::cacheParams()
{
    raw = std::make_unique<RawParams>();
    auto& r = *raw; auto& s = apvts;
    r.oscACtrl = r.get (s, pid::oscACtrl);  r.oscAPitch = r.get (s, pid::oscAPitch); r.oscAFine = r.get (s, pid::oscAFine);
    r.oscAShape = r.get (s, pid::oscAShape); r.oscALevel = r.get (s, pid::oscALevel); r.oscASub = r.get (s, pid::oscASub);
    r.accDecay = r.get (s, pid::accDecay);  r.mainDecay = r.get (s, pid::mainDecay); r.ampShape = r.get (s, pid::ampShape);
    r.bass = r.get (s, pid::bassBoost);     r.odType = r.get (s, pid::odType);       r.overdrive = r.get (s, pid::overdrive);
    r.ampAccent = r.get (s, pid::ampAccent); r.volume = r.get (s, pid::volume);
    r.oscBCtrl = r.get (s, pid::oscBCtrl);  r.oscBPitch = r.get (s, pid::oscBPitch); r.oscBFine = r.get (s, pid::oscBFine);
    r.oscBShape = r.get (s, pid::oscBShape); r.oscBLevel = r.get (s, pid::oscBLevel); r.oscBSub = r.get (s, pid::oscBSub);
    r.sync = r.get (s, pid::hardSync);      r.noise = r.get (s, pid::noiseLevel);
    r.gain = r.get (s, pid::fltGain);       r.slope = r.get (s, pid::fltSlope);      r.cutoff = r.get (s, pid::fltCutoff);
    r.res = r.get (s, pid::fltRes);         r.resMax = r.get (s, pid::fltResMax);    r.fltAccent = r.get (s, pid::fltAccent);
    r.hpf = r.get (s, pid::hpfCutoff);      r.glide = r.get (s, pid::glideTime);
    r.pmShapeBA = r.get (s, pid::pmShapeBA); r.pmAmtBA = r.get (s, pid::pmAmtBA);
    r.pmShapeAB = r.get (s, pid::pmShapeAB); r.pmAmtAB = r.get (s, pid::pmAmtAB);
    r.pmDecay = r.get (s, pid::pmDecay);    r.pmEnv = r.get (s, pid::pmEnvAmt);
    r.fmType = r.get (s, pid::fmType);      r.fmCv = r.get (s, pid::fmCvAmt);        r.fmShapeB = r.get (s, pid::fmShapeB);
    r.fmAmtB = r.get (s, pid::fmAmtB);      r.fenvDecay = r.get (s, pid::fenvDecay); r.fenvAmt = r.get (s, pid::fenvAmt);
    r.lfoRate = r.get (s, pid::lfoRate);    r.lfoShape = r.get (s, pid::lfoShape);   r.lfoDest = r.get (s, pid::lfoDest);
    r.lfoAmt = r.get (s, pid::lfoAmt);
    r.run = r.get (s, pid::seqRun);         r.hostSync = r.get (s, pid::seqSync);    r.tempo = r.get (s, pid::seqTempo);
    r.rate = r.get (s, pid::seqRate);       r.length = r.get (s, pid::seqLength);    r.swing = r.get (s, pid::seqSwing);
    r.pattern = r.get (s, pid::seqPattern); r.trans = r.get (s, pid::seqTrans);      r.keyTrans = r.get (s, pid::seqKeyTrans);
    r.remixOn = r.get (s, pid::remixOn);    r.remixX = r.get (s, pid::remixX);       r.remixY = r.get (s, pid::remixY);
    r.drift = r.get (s, pid::oscDrift);     r.release = r.get (s, pid::ampRelease);  r.boost = r.get (s, pid::outBoost);
    r.limiter = r.get (s, pid::outLimiter); r.width = r.get (s, pid::outWidth);      r.osMode = r.get (s, pid::osMode);
    r.human = r.get (s, pid::seqHuman);     r.chain = r.get (s, pid::seqChain);
    r.envMode = r.get (s, pid::envMode);    r.accFltDecay = r.get (s, pid::accFltDecay); r.preDrive = r.get (s, pid::preDrive);
    r.rubber = r.get (s, pid::modRubber);   r.envPlus = r.get (s, pid::modEnvPlus);  r.accPlus = r.get (s, pid::modAccPlus);
    r.zeroGlide = r.get (s, pid::modZeroGlide); r.manAccent = r.get (s, pid::manAccent); r.manSlide = r.get (s, pid::manSlide);
}

bool PhotonProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && layouts.getMainInputChannelSet().isDisabled();
}

void PhotonProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    using OS = juce::dsp::Oversampling<float>;
    osHQ  = std::make_unique<OS> (1, 2, OS::filterHalfBandFIREquiripple, true,  true);   // 4x, max quality
    osEco = std::make_unique<OS> (1, 1, OS::filterHalfBandFIREquiripple, false, true);   // 2x, light
    osHQ->initProcessing ((size_t) samplesPerBlock);
    osEco->initProcessing ((size_t) samplesPerBlock);
    osHQ->reset(); osEco->reset();

    const int latHQ  = juce::roundToInt (osHQ->getLatencyInSamples());
    const int latEco = juce::roundToInt (osEco->getLatencyInSamples());
    ecoDelayLen = juce::jmax (0, latHQ - latEco);
    ecoDelay.assign ((size_t) (ecoDelayLen + 1), 0.f);
    ecoDelayPos = 0;
    setLatencySamples (latHQ);                       // constant in both modes

    mono.setSize (1, samplesPerBlock, false, true, false);

    osActive.store (raw->osMode->load() > 0.5f ? 1 : 0);
    osFadeState = Fade::Idle; osFade = 1.f;
    osFadeStep = 1.f / (float) juce::jmax (1.0, 0.006 * sampleRate);   // 6 ms fade

    voice.prepare (sampleRate * (osActive.load() == 1 ? 4.0 : 2.0));
    output.prepare (sampleRate, samplesPerBlock);
    sequencer.prepare (sampleRate);
    numHeld = 0; keyTranspose = 0; freePpq = 0.0;

    preparedRate.store (sampleRate);
    preparedBlock.store (samplesPerBlock);
}

void PhotonProcessor::readParams (dsp::VoiceParams& v, SeqSettings& s, int& lfoRate, int& lfoShape) const noexcept
{
    auto& r = *raw;
    auto f = [] (std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    auto i = [] (std::atomic<float>* a) { return (int) std::lround (a->load (std::memory_order_relaxed)); };

    v.oscAFixed = i (r.oscACtrl) == 1; v.oscAPitch = f (r.oscAPitch); v.oscAFine = f (r.oscAFine);
    v.oscAShape = f (r.oscAShape);     v.oscALevel = f (r.oscALevel); v.oscASub = f (r.oscASub);
    v.oscBFixed = i (r.oscBCtrl) == 1; v.oscBPitch = f (r.oscBPitch); v.oscBFine = f (r.oscBFine);
    v.oscBShape = f (r.oscBShape);     v.oscBLevel = f (r.oscBLevel); v.oscBSub = f (r.oscBSub);
    v.sync = f (r.sync) > 0.5f;        v.noise = f (r.noise);
    v.pmShapeBA = f (r.pmShapeBA); v.pmAmtBA = f (r.pmAmtBA); v.pmShapeAB = f (r.pmShapeAB); v.pmAmtAB = f (r.pmAmtAB);
    v.pmDecayMs = f (r.pmDecay);   v.pmEnvSt = f (r.pmEnv);   v.glideMs = f (r.glide);
    v.gainDb = f (r.gain); v.slope = i (r.slope); v.cutoffHz = f (r.cutoff); v.res = f (r.res);
    v.resMax = f (r.resMax); v.fltAccent = f (r.fltAccent); v.hpfHz = f (r.hpf);
    v.cvType = i (r.fmType); v.cvAmt = f (r.fmCv); v.fmShapeB = f (r.fmShapeB); v.fmAmtB = f (r.fmAmtB);
    v.fenvDecayMs = f (r.fenvDecay); v.fenvAmtOct = f (r.fenvAmt);
    v.accDecayMs = f (r.accDecay); v.mainDecayMs = f (r.mainDecay); v.overdrive = f (r.overdrive);
    v.ampAccent = f (r.ampAccent); v.volumeDb = f (r.volume);
    v.gateMode = i (r.ampShape) == 1; v.bassBoost = i (r.bass) == 1; v.phaseOd = i (r.odType) == 1;
    v.lfoDest = i (r.lfoDest); v.lfoAmt = f (r.lfoAmt);
    v.drift = f (r.drift); v.releaseMs = f (r.release);
    v.envMode = i (r.envMode); v.accFltDecayMs = f (r.accFltDecay); v.preDrive = f (r.preDrive);
    v.rubber = f (r.rubber); v.envPlus = f (r.envPlus) > 0.5f; v.accPlus = f (r.accPlus) > 0.5f;
    v.zeroGlide = f (r.zeroGlide) > 0.5f; v.manAccent = f (r.manAccent) > 0.5f; v.manSlide = f (r.manSlide) > 0.5f;

    s.run = f (r.run) > 0.5f; s.hostSync = f (r.hostSync) > 0.5f; s.tempo = f (r.tempo);
    s.swing = f (r.swing); s.rate = i (r.rate); s.length = i (r.length); s.pattern = i (r.pattern) - 1;
    s.transpose = i (r.trans); s.remix = f (r.remixOn) > 0.5f; s.remixX = f (r.remixX); s.remixY = f (r.remixY);
    s.humanize = f (r.human); s.chain = i (r.chain);
    lfoRate = i (r.lfoRate); lfoShape = i (r.lfoShape);
}

float PhotonProcessor::lfoValue (double ppq, int rate, int shape) const noexcept
{
    static constexpr double len[] = { 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 1.0 / 3.0, 1.0 / 6.0, 0.125 };
    const double l = len[juce::jlimit (0, 9, rate)];
    const double cycles = ppq / l;
    const float ph = (float) (cycles - std::floor (cycles));
    switch (shape)
    {
        case 1:  return 1.f - 2.f * ph;                                    // saw down
        case 2:  return ph < 0.5f ? 1.f : -1.f;                            // square
        case 3:                                                            // sample & hold
        {
            auto h = (uint32_t) (int64_t) std::floor (cycles) * 2654435761u;
            h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
            return (float) (h & 0xFFFF) / 32767.5f - 1.f;
        }
        default: return ph < 0.5f ? 4.f * ph - 1.f : 3.f - 4.f * ph;       // triangle
    }
}

void PhotonProcessor::handleMidi (const juce::MidiMessage& m, bool seqOwnsVoice) noexcept
{
    if (m.isNoteOn())
    {
        const int note = m.getNoteNumber();
        if (seqOwnsVoice && raw->keyTrans->load() > 0.5f) { keyTranspose = note - 60; return; }

        const bool legato = numHeld > 0;
        if (numHeld < (int) held.size()) held[(size_t) numHeld++] = note;
        heldAccent = m.getVelocity() >= 100;                          // velocity >= 100 -> accent
        voice.noteOn (note, heldAccent, legato);                      // overlapping notes slide (303-style)
    }
    else if (m.isNoteOff())
    {
        const int note = m.getNoteNumber();
        for (int k = 0; k < numHeld; ++k)
            if (held[(size_t) k] == note)
            {
                for (int j = k; j < numHeld - 1; ++j) held[(size_t) j] = held[(size_t) j + 1];
                --numHeld; break;
            }
        if (seqOwnsVoice) return;
        if (numHeld > 0) voice.noteOn (held[(size_t) numHeld - 1], heldAccent, true);
        else             voice.noteOff();
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        numHeld = 0;
        voice.noteOff();
    }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        if (cc < 0 || cc > 127) return;

        int learning = learnParam.load (std::memory_order_relaxed);
        if (learning >= 0 && learnParam.compare_exchange_strong (learning, -1))
        {
            // `learning` still holds the parameter index after a successful exchange
            for (auto& c : ccMap) { int expected = learning; c.compare_exchange_strong (expected, -1); }  // one CC per param
            ccMap[(size_t) cc].store (learning);
        }

        const int target = ccMap[(size_t) cc].load (std::memory_order_relaxed);
        if (target >= 0)
        {
            int s1, n1, s2, n2;
            ccFifo.prepareToWrite (1, s1, n1, s2, n2);
            if (n1 > 0)      ccQueue[(size_t) s1] = { target, (float) m.getControllerValue() / 127.f };
            else if (n2 > 0) ccQueue[(size_t) s2] = { target, (float) m.getControllerValue() / 127.f };
            ccFifo.finishedWrite (n1 + n2);
        }
    }
}

void PhotonProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0 || osHQ == nullptr || osEco == nullptr) return;
    if (n > mono.getNumSamples()) { buffer.clear(); return; }   // host broke its max-block promise
    lastBlock.store (n, std::memory_order_relaxed);

    if (panicRequest.exchange (false))
    {
        numHeld = 0; keyTranspose = 0;
        voice.noteOff(); voice.reset();
    }
    if (seqResetRequest.exchange (false))
    {
        sequencer.reset(); keyTranspose = 0;
        voice.noteOff();
    }

    dsp::VoiceParams vp; SeqSettings ss; int lfoRate = 4, lfoShape = 0;
    readParams (vp, ss, lfoRate, lfoShape);
    voice.setParams (vp);

    static constexpr float boostDb[] = { 0.f, 6.f, 12.f };
    output.setTargets (boostDb[juce::jlimit (0, 2, (int) std::lround (raw->boost->load()))],
                       raw->width->load(), raw->limiter->load() > 0.5f);

    // ---- oversampling mode: fade out, switch, fade in (constant latency) -------------
    const int wantOs = raw->osMode->load() > 0.5f ? 1 : 0;
    if (wantOs != osActive.load (std::memory_order_relaxed) && osFadeState == Fade::Idle)
        osFadeState = Fade::Out;

    // ---- host timing ----------------------------------------------------------------
    HostTiming ht;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            ht.hasHost = true;
            ht.playing = pos->getIsPlaying();
            if (auto b = pos->getBpm()) ht.bpm = *b;
            if (auto q = pos->getPpqPosition()) ht.ppq = *q; else ht.hasHost = false;
        }
    const double bpm = (ss.hostSync && ht.hasHost) ? ht.bpm : (double) ss.tempo;
    liveBpm.store ((float) bpm, std::memory_order_relaxed);

    // ---- sequencer events (sample-accurate, from PPQ phase) ------------------------------
    const int numSeq = sequencer.process (n, ht, ss, bank, keyTranspose, seqEvents.data());
    const bool seqOwns = sequencer.isRunning();
    liveRunning.store (seqOwns, std::memory_order_relaxed);

    // ---- render at the oversampled rate ------------------------------------------------------
    auto& os = osActive.load (std::memory_order_relaxed) == 1 ? *osHQ : *osEco;
    const int osMul = osActive.load (std::memory_order_relaxed) == 1 ? 4 : 2;

    mono.clear (0, 0, n);
    juce::dsp::AudioBlock<float> base (mono.getArrayOfWritePointers(), 1, (size_t) n);
    auto up = os.processSamplesUp (base);
    float* osData = up.getChannelPointer (0);

    const double ppqPerSample = bpm / 60.0 / getSampleRate();
    const double lfoBase = (ht.hasHost && ht.playing) ? ht.ppq : freePpq;

    auto midiIt = midi.cbegin();
    int si = 0, pos = 0;
    while (pos < n)
    {
        while (si < numSeq && seqEvents[(size_t) si].sample <= pos)
        {
            const auto& e = seqEvents[(size_t) si++];
            if (e.type == SeqEvent::NoteOn) voice.noteOn (e.note, e.accent, e.slide, e.accAmt);
            else                            voice.noteOff();
        }
        while (midiIt != midi.cend() && (*midiIt).samplePosition <= pos)
        {
            handleMidi ((*midiIt).getMessage(), seqOwns);
            ++midiIt;
        }

        int end = juce::jmin (n, pos + kChunk);
        if (si < numSeq)              end = juce::jmin (end, juce::jmax (pos + 1, seqEvents[(size_t) si].sample));
        if (midiIt != midi.cend())    end = juce::jmin (end, juce::jmax (pos + 1, (*midiIt).samplePosition));

        voice.setLfo (lfoValue (lfoBase + pos * ppqPerSample, lfoRate, lfoShape));
        voice.render (osData + (size_t) pos * (size_t) osMul, (end - pos) * osMul);
        pos = end;
    }
    while (midiIt != midi.cend()) { handleMidi ((*midiIt).getMessage(), seqOwns); ++midiIt; }
    freePpq = lfoBase + n * ppqPerSample;

    os.processSamplesDown (base);
    liveCutoff.store (voice.getCurrentCutoffHz(), std::memory_order_relaxed);

    float* m = mono.getWritePointer (0);

    // Eco latency compensation (keeps the reported latency exact in both modes)
    if (osActive.load (std::memory_order_relaxed) == 0 && ecoDelayLen > 0)
        for (int i = 0; i < n; ++i)
        {
            const float in = m[i];
            m[i] = ecoDelay[(size_t) ecoDelayPos];
            ecoDelay[(size_t) ecoDelayPos] = in;
            ecoDelayPos = (ecoDelayPos + 1) % ecoDelayLen;
        }

    // click-free mode switch
    if (osFadeState != Fade::Idle || osFade < 1.f)
    {
        const float target = osFadeState == Fade::Out ? 0.f : 1.f;
        for (int i = 0; i < n; ++i)
        {
            osFade = target > osFade ? juce::jmin (target, osFade + osFadeStep) : juce::jmax (target, osFade - osFadeStep);
            m[i] *= osFade;
        }
        if (osFadeState == Fade::Out && osFade <= 0.f)
        {
            osActive.store (wantOs);
            voice.prepare (getSampleRate() * (wantOs == 1 ? 4.0 : 2.0));
            osHQ->reset(); osEco->reset();
            std::fill (ecoDelay.begin(), ecoDelay.end(), 0.f);
            osFadeState = Fade::In;
        }
        else if (osFadeState == Fade::In && osFade >= 1.f)
        {
            osFadeState = Fade::Idle;
        }
    }

    // ---- output stage: boost -> width -> safety ceiling ------------------------------------
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    output.process (m, L, R, n);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, L, n);
    liveGr.store (output.getGainReductionDb(), std::memory_order_relaxed);
    // MIDI is left untouched in `midi`: hosts that route plugin MIDI out get pass-through.
}

// ---- message-thread services ------------------------------------------------------------
void PhotonProcessor::timerCallback()
{
    int s1, n1, s2, n2;
    ccFifo.prepareToRead (ccFifo.getNumReady(), s1, n1, s2, n2);
    auto apply = [this] (int start, int num)
    {
        for (int k = 0; k < num; ++k)
        {
            const auto [idx, value] = ccQueue[(size_t) (start + k)];
            if (auto* p = paramList[idx])
                p->setValueNotifyingHost (value);
        }
    };
    apply (s1, n1); apply (s2, n2);
    ccFifo.finishedRead (n1 + n2);
}

void PhotonProcessor::setSkin (int s) noexcept { skin.store (juce::jlimit (0, kNumSkins - 1, s)); }

void PhotonProcessor::patternsChanged()
{
    updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
}

void PhotonProcessor::initPatch()
{
    applyInitPatch (apvts);
    currentProgram = -1;
}

int PhotonProcessor::paramIndex (const juce::String& id) const
{
    for (int i = 0; i < paramList.size(); ++i)
        if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (paramList[i]))
            if (p->getParameterID() == id) return i;
    return -1;
}

void PhotonProcessor::beginMidiLearn (const juce::String& id) { learnParam.store (paramIndex (id)); }

juce::String PhotonProcessor::learningParamId() const
{
    const int i = learnParam.load();
    if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (paramList[i])) return p->getParameterID();
    return {};
}

int PhotonProcessor::ccForParam (const juce::String& id) const
{
    const int idx = paramIndex (id);
    if (idx < 0) return -1;
    for (int cc = 0; cc < 128; ++cc)
        if (ccMap[(size_t) cc].load() == idx) return cc;
    return -1;
}

void PhotonProcessor::clearMidiMapping (const juce::String& id)
{
    const int idx = paramIndex (id);
    for (auto& c : ccMap) { int expected = idx; c.compare_exchange_strong (expected, -1); }
}

void PhotonProcessor::clearAllMidiMappings()
{
    for (auto& c : ccMap) c.store (-1);
    learnParam.store (-1);
}

int PhotonProcessor::numMidiMappings() const
{
    int n = 0;
    for (auto& c : ccMap) if (c.load() >= 0) ++n;
    return n;
}

void PhotonProcessor::restoreKeepingTransport (const juce::ValueTree& tree)
{
    const float run  = raw->run->load(), sync = raw->hostSync->load();
    apvts.replaceState (tree.createCopy());
    if (auto* p = apvts.getParameter (pid::seqRun))  p->setValueNotifyingHost (p->convertTo0to1 (run));
    if (auto* p = apvts.getParameter (pid::seqSync)) p->setValueNotifyingHost (p->convertTo0to1 (sync));
}

void PhotonProcessor::selectAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot) return;
    abState[(size_t) abSlot] = apvts.copyState();
    if (abState[(size_t) slot].isValid()) restoreKeepingTransport (abState[(size_t) slot]);
    else                                  abState[(size_t) slot] = apvts.copyState();   // first visit: start as a copy
    abSlot = slot;
}

void PhotonProcessor::copyAToB()
{
    if (abSlot == 0)
    {
        abState[1] = apvts.copyState();
    }
    else
    {
        const auto a = abState[0].isValid() ? abState[0] : apvts.copyState();
        restoreKeepingTransport (a);
        abState[1] = a.createCopy();
    }
}

juce::String PhotonProcessor::importSysex (const juce::File& f)
{
    juce::MemoryBlock data;
    if (! f.loadFileAsData (data)) return "Could not read " + f.getFileName() + ".";
    if (data.getSize() > 4 * 1024 * 1024) return f.getFileName() + " is too large to be an FR-777 dump.";

    const auto r = syx777::parse (data.getData(), data.getSize());
    if (r.kind != syx777::DumpResult::Patterns) return r.message;

    importedRaw = r.patternData;
    importedName = f.getFileNameWithoutExtension().substring (0, 24);
    library.setImported (importedRaw, importedName);
    patternsChanged();
    return r.message + " They are in the pattern browser under \"Imported\".";
}

// ---- programs -----------------------------------------------------------------------------
int PhotonProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String PhotonProcessor::getProgramName (int index)
{
    auto& p = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? juce::String (p[(size_t) index].name) : juce::String();
}

void PhotonProcessor::setCurrentProgram (int index)
{
    auto& p = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) p.size())) return;
    snapshotPatterns();
    currentProgram = index;
    applyPreset (p[(size_t) index], apvts, bank);
    patternsChanged();
}

// ---- state --------------------------------------------------------------------------------
void PhotonProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    for (auto name : { "PATTERNS", "MIDIMAP", "AB", "IMPORTED" })
        if (auto old = state.getChildWithName (name); old.isValid()) state.removeChild (old, nullptr);

    state.appendChild (bank.toValueTree(), nullptr);

    juce::ValueTree map ("MIDIMAP");
    for (int cc = 0; cc < 128; ++cc)
    {
        const int idx = ccMap[(size_t) cc].load();
        if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (paramList[idx]))
        {
            juce::ValueTree e ("MAP");
            e.setProperty ("cc", cc, nullptr);
            e.setProperty ("param", p->getParameterID(), nullptr);
            map.appendChild (e, nullptr);
        }
    }
    state.appendChild (map, nullptr);

    juce::ValueTree ab ("AB");
    ab.setProperty ("slot", abSlot, nullptr);
    for (int i = 0; i < 2; ++i)
        if (abState[(size_t) i].isValid())
        {
            juce::ValueTree s (i == 0 ? "A" : "B");
            s.appendChild (abState[(size_t) i].createCopy(), nullptr);
            ab.appendChild (s, nullptr);
        }
    state.appendChild (ab, nullptr);

    if (importedRaw.getSize() > 0)
    {
        juce::ValueTree imp ("IMPORTED");
        imp.setProperty ("name", importedName, nullptr);
        imp.setProperty ("data", importedRaw.toBase64Encoding(), nullptr);
        state.appendChild (imp, nullptr);
    }

    state.setProperty ("skin", skin.load(), nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("editorScale", editorScale.load(), nullptr);
    state.setProperty ("version", Photon::kVersion, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void PhotonProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto tree = juce::ValueTree::fromXml (*xml);
    const auto version = tree.getProperty ("version", "").toString();

    bank.fromValueTree (tree.getChildWithName ("PATTERNS"));
    skin.store (migrateSkinIndex ((int) tree.getProperty ("skin", 0), version));
    currentProgram = (int) tree.getProperty ("program", 0);
    editorScale.store (juce::jlimit (0.5f, 1.5f, (float) tree.getProperty ("editorScale", 0.85f)));

    for (auto& c : ccMap) c.store (-1);
    for (auto e : tree.getChildWithName ("MIDIMAP"))
    {
        const int cc = (int) e.getProperty ("cc", -1), idx = paramIndex (e.getProperty ("param").toString());
        if (cc >= 0 && cc < 128 && idx >= 0) ccMap[(size_t) cc].store (idx);
    }

    auto ab = tree.getChildWithName ("AB");
    abSlot = juce::jlimit (0, 1, (int) ab.getProperty ("slot", 0));
    abState[0] = ab.getChildWithName ("A").getChild (0).createCopy();
    abState[1] = ab.getChildWithName ("B").getChild (0).createCopy();

    if (auto imp = tree.getChildWithName ("IMPORTED"); imp.isValid())
    {
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding (imp.getProperty ("data").toString()))
        {
            importedRaw = mb;
            importedName = imp.getProperty ("name").toString();
            library.setImported (importedRaw, importedName);
        }
    }

    for (auto name : { "PATTERNS", "MIDIMAP", "AB", "IMPORTED" })
        if (auto c = tree.getChildWithName (name); c.isValid()) tree.removeChild (c, nullptr);
    apvts.replaceState (tree);

    auto setReal = [this] (const char* id, float v)
    {
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    };

    // Sessions saved before v0.1.2 have no envelope-mode / mod parameters. Give them the
    // neutral settings and the 777 Blip VCA they were made with (not whatever the
    // constructor's default preset left behind).
    if (version.isEmpty() || version == "0.1.0" || version == "0.1.1")
    {
        for (auto* id : { pid::accFltDecay, pid::preDrive, pid::modRubber, pid::modEnvPlus,
                          pid::modAccPlus, pid::modZeroGlide })
            if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->getDefaultValue());
        setReal (pid::envMode, 1.f);
    }

    // Manual Accent / Slide are momentary performance buttons: never restored "held".
    setReal (pid::manAccent, 0.f);
    setReal (pid::manSlide, 0.f);
}

juce::AudioProcessorEditor* PhotonProcessor::createEditor() { return new PhotonEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PhotonProcessor(); }
