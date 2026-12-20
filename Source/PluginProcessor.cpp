#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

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
    // named pointers
    std::atomic<float> *oscACtrl, *oscAPitch, *oscAFine, *oscAShape, *oscALevel, *oscASub,
                       *accDecay, *mainDecay, *ampShape, *bass, *odType, *overdrive, *ampAccent, *volume,
                       *oscBCtrl, *oscBPitch, *oscBFine, *oscBShape, *oscBLevel, *oscBSub, *sync, *noise,
                       *gain, *slope, *cutoff, *res, *resMax, *fltAccent, *hpf, *glide,
                       *pmShapeBA, *pmAmtBA, *pmShapeAB, *pmAmtAB, *pmDecay, *pmEnv,
                       *fmType, *fmCv, *fmShapeB, *fmAmtB, *fenvDecay, *fenvAmt,
                       *lfoRate, *lfoShape, *lfoDest, *lfoAmt,
                       *run, *hostSync, *tempo, *rate, *length, *swing, *pattern, *trans, *keyTrans,
                       *remixOn, *remixX, *remixY;
};

PhotonProcessor::PhotonProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PHOTON333", Photon::createParameterLayout())
{
    cacheParams();
    setCurrentProgram (0);
}

PhotonProcessor::~PhotonProcessor() = default;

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
}

bool PhotonProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && layouts.getMainInputChannelSet().isDisabled();
}

void PhotonProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        1, kOsFactorLog2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampler->initProcessing ((size_t) samplesPerBlock);
    oversampler->reset();
    setLatencySamples (juce::roundToInt (oversampler->getLatencyInSamples()));

    mono.setSize (1, samplesPerBlock, false, true, false);

    voice.prepare (sampleRate * (double) (1 << kOsFactorLog2));
    sequencer.prepare (sampleRate);
    numHeld = 0; keyTranspose = 0; freePpq = 0.0;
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

    s.run = f (r.run) > 0.5f; s.hostSync = f (r.hostSync) > 0.5f; s.tempo = f (r.tempo);
    s.swing = f (r.swing); s.rate = i (r.rate); s.length = i (r.length); s.pattern = i (r.pattern) - 1;
    s.transpose = i (r.trans); s.remix = f (r.remixOn) > 0.5f; s.remixX = f (r.remixX); s.remixY = f (r.remixY);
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
}

void PhotonProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0 || oversampler == nullptr) return;
    if (n > mono.getNumSamples()) { buffer.clear(); return; }   // host broke its max-block promise

    dsp::VoiceParams vp; SeqSettings ss; int lfoRate = 4, lfoShape = 0;
    readParams (vp, ss, lfoRate, lfoShape);
    voice.setParams (vp);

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

    // ---- sequencer events -------------------------------------------------------------
    const int numSeq = sequencer.process (n, ht, ss, bank, keyTranspose, seqEvents.data());
    const bool seqOwns = sequencer.isRunning();
    liveRunning.store (seqOwns, std::memory_order_relaxed);

    // ---- render at 4x ------------------------------------------------------------------
    mono.clear (0, 0, n);
    juce::dsp::AudioBlock<float> base (mono.getArrayOfWritePointers(), 1, (size_t) n);
    auto up = oversampler->processSamplesUp (base);
    float* os = up.getChannelPointer (0);
    const int osMul = 1 << kOsFactorLog2;

    const double ppqPerSample = bpm / 60.0 / getSampleRate();
    const double lfoBase = (ht.hasHost && ht.playing) ? ht.ppq : freePpq;

    auto midiIt = midi.cbegin();
    int si = 0, pos = 0;
    while (pos < n)
    {
        // apply every event due at `pos`
        while (si < numSeq && seqEvents[(size_t) si].sample <= pos)
        {
            const auto& e = seqEvents[(size_t) si++];
            if (e.type == SeqEvent::NoteOn) voice.noteOn (e.note, e.accent, e.slide);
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
        voice.render (os + (size_t) pos * (size_t) osMul, (end - pos) * osMul);
        pos = end;
    }
    freePpq = lfoBase + n * ppqPerSample;

    oversampler->processSamplesDown (base);
    liveCutoff.store (voice.getCurrentCutoffHz(), std::memory_order_relaxed);

    const float* src = mono.getReadPointer (0);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, src, n);
    // MIDI is left untouched in `midi`: hosts that route plugin MIDI out get pass-through.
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
    currentProgram = index;
    applyPreset (p[(size_t) index], apvts, bank);
}

// ---- state --------------------------------------------------------------------------------
void PhotonProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    if (auto old = state.getChildWithName ("PATTERNS"); old.isValid()) state.removeChild (old, nullptr);
    state.appendChild (bank.toValueTree(), nullptr);
    state.setProperty ("skin", skin.load(), nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("version", "0.1.0", nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void PhotonProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto tree = juce::ValueTree::fromXml (*xml);
    bank.fromValueTree (tree.getChildWithName ("PATTERNS"));
    skin.store (juce::jlimit (0, 2, (int) tree.getProperty ("skin", 0)));
    currentProgram = (int) tree.getProperty ("program", 0);
    apvts.replaceState (tree);
}

juce::AudioProcessorEditor* PhotonProcessor::createEditor() { return new PhotonEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PhotonProcessor(); }
