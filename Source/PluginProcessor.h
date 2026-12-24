#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"
#include "dsp/Voice.h"
#include "dsp/OutputStage.h"
#include "dsp/Effects.h"
#include "seq/Sequencer.h"
#include "seq/PatternTools.h"
#include "seq/Library.h"

class PhotonProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    PhotonProcessor();
    ~PhotonProcessor() override;    // out-of-line: RawParams is incomplete here

    // ---- AudioProcessor -------------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Neptune Photon 333"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    // The host sees one program: the current patch. Some hosts store the program number next
    // to our state and send it again on reload, which would replace the saved patch with a
    // factory preset. Presets are loaded from our own menu instead.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Current Patch"; }
    void changeProgramName (int, const juce::String&) override {}

    // ---- Factory presets (message thread) ----------------------------------------------
    int  numPresets() const;
    int  currentPreset() const noexcept { return presetIndex; }        // -1 = init / user patch
    juce::String presetName (int index) const;
    void loadPreset (int index);
    void clearPresetName() noexcept { presetIndex = -1; }

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- Shared with the editor (message thread unless noted) -----------------------
    juce::AudioProcessorValueTreeState apvts;
    Photon::PatternBank bank;               // lock-free: written here, read by the audio thread
    Photon::PatternHistory history;         // bounded undo/redo of the bank
    Photon::PatternLibrary library;         // factory / 777 / imported patterns

    int  getSkin() const noexcept { return skin.load(); }
    void setSkin (int s);
    float getEditorScale() const noexcept { return editorScale.load(); }
    void  setEditorScale (float s) noexcept { editorScale.store (juce::jlimit (0.5f, 1.5f, s)); }

    // UI state that travels with the project
    bool isBasicMode() const noexcept   { return basicMode.load(); }
    void setBasicMode (bool b)          { if (basicMode.exchange (b) != b) uiStateChanged(); }
    bool isMonitorOn() const noexcept   { return monitorOn.load(); }
    void setMonitorOn (bool b)          { if (monitorOn.exchange (b) != b) uiStateChanged(); }
    int  getGridPage() const noexcept   { return gridPage.load(); }
    /** False until the host has started the audio: the live values below mean nothing before that. */
    bool hasRun() const noexcept        { return audioSeen.load (std::memory_order_relaxed); }
    /** Envelope the monitor edits: 0 = Amp, 1 = Filter. */
    int  getMonitorTarget() const noexcept { return monitorTarget.load(); }
    void setMonitorTarget (int t)       { t = juce::jlimit (0, 1, t); if (monitorTarget.exchange (t) != t) uiStateChanged(); }
    void setGridPage (int p)            { if (gridPage.exchange (p) != p) uiStateChanged(); }
    struct BrowserState { juce::String category, tag, key; };
    BrowserState browserState;                                         // last library selection (message thread)
    int  getStateRevision() const noexcept { return stateRevision.load(); }   // bumps after every restore

    // Waveform monitor: the audio thread only writes while the monitor is really on screen.
    static constexpr int kScopeSize = 2048;
    void setScopeActive (bool b) noexcept { scopeActive.store (b); }
    int  getScopeWritePos() const noexcept { return scopePos.load (std::memory_order_acquire); }
    float getScopeSample (int i) const noexcept { return scope[(size_t) (i & (kScopeSize - 1))].load (std::memory_order_relaxed); }

    int  getPlayingStep() const noexcept   { return sequencer.uiStep.load(); }
    int  getPlayingPattern() const noexcept{ return sequencer.uiPattern.load(); }
    float getLiveCutoff() const noexcept   { return liveCutoff.load(); }
    float getHostBpm() const noexcept      { return liveBpm.load(); }
    float getLimiterGrDb() const noexcept  { return liveGr.load(); }
    bool isSeqRunning() const noexcept     { return liveRunning.load(); }
    void bumpRemixSeed() noexcept          { sequencer.remixSeed.fetch_add (1); }
    Photon::PatternSteps bakeRemix (int pattern) const noexcept
    {
        return sequencer.bakeRemix (bank, pattern, (int) apvts.getRawParameterValue (pid::seqLength)->load(),
                                    apvts.getRawParameterValue (pid::remixX)->load(), apvts.getRawParameterValue (pid::remixY)->load());
    }

    /** Call BEFORE any pattern edit you want undoable (snapshots the bank). */
    void snapshotPatterns() { history.push (bank.snapshot()); }
    void patternsChanged();                 // tells the host the non-parameter state changed

    // utilities
    void panic() noexcept         { panicRequest.store (true); }
    void resetSequencer() noexcept{ seqResetRequest.store (true); }
    void initPatch();

    // A/B comparator
    int  getABSlot() const noexcept { return abSlot; }
    void selectAB (int slot);
    void copyAToB();

    // MIDI learn (mappings saved in plugin state)
    void beginMidiLearn (const juce::String& paramId);
    void cancelMidiLearn() noexcept { learnParam.store (-1); }
    bool isLearning() const noexcept { return learnParam.load() >= 0; }
    juce::String learningParamId() const;
    int  ccForParam (const juce::String& paramId) const;
    void clearMidiMapping (const juce::String& paramId);
    void clearAllMidiMappings();
    int  numMidiMappings() const;

    // SysEx import (message thread). Returns a user-facing message.
    juce::String importSysex (const juce::File&);

    // diagnostics
    double getPreparedRate() const noexcept  { return preparedRate.load(); }
    int    getPreparedBlock() const noexcept { return preparedBlock.load(); }
    int    getLastBlock() const noexcept     { return lastBlock.load(); }
    int    getOsFactor() const noexcept      { return osActive.load() == 1 ? 4 : 2; }

private:
    struct RawParams;                                   // cached std::atomic<float>* pointers
    void cacheParams();
    void readParams (Photon::dsp::VoiceParams&, Photon::SeqSettings&, int& lfoRate, int& lfoShape) const noexcept;
    void readFxParams() noexcept;
    float lfoValue (double ppq, int rate, int shape) const noexcept;
    void startNote (int note, bool accent, bool slide, float accentAmt = 1.f) noexcept;    // both sides
    void stopNote() noexcept;
    void startRightVoice (const Photon::dsp::VoiceParams& rightParams) noexcept;
    float spreadAmount() const noexcept;                // 0..1; 0 on a mono track
    void handleMidi (const juce::MidiMessage&, bool seqOwnsVoice) noexcept;
    void handleMidiGroup (juce::MidiBufferIterator begin, juce::MidiBufferIterator end, bool seqOwnsVoice) noexcept;
    bool isHeld (int note) const noexcept;
    void uiStateChanged();
    void completeState (juce::ValueTree&) const;        // adds parameters an older version did not save
    void timerCallback() override;                      // applies queued MIDI-CC values (message thread)
    void restoreKeepingTransport (const juce::ValueTree&);
    int  paramIndex (const juce::String& id) const;

    std::unique_ptr<RawParams> raw;
    // Spread at 0 %: `voice` alone, copied to both channels. Above 0 %: `voiceR` is a second,
    // slightly different voice for the right side. It sleeps (no CPU) whenever Spread is 0.
    Photon::dsp::Voice voice, voiceR;
    bool  rightOn = false;
    float rightMix = 0.f, rightStep = 0.001f;           // fades the right voice in and out
    Photon::dsp::OnePoleLP bassKeep1, bassKeep2;        // keep the low end identical on both sides
    Photon::dsp::Smooth fxTrimGain;
    Photon::dsp::Phaser phaser;
    Photon::dsp::Chorus chorus;
    Photon::dsp::OutputStage output;
    Photon::Sequencer sequencer;

    // Eco (2x) / HQ (4x): both prepared up front; latency is always reported as the
    // (measured) HQ figure and Eco is delay-compensated, so switching never changes host latency.
    std::unique_ptr<juce::dsp::Oversampling<float>> osHQ, osEco, osHQR, osEcoR;
    std::vector<float> ecoDelay, ecoDelayR; int ecoDelayLen = 0, ecoDelayPos = 0;
    std::atomic<int> osActive { 1 };
    enum class Fade { Idle, Out, In } osFadeState = Fade::Idle;
    float osFade = 1.f, osFadeStep = 0.01f;

    juce::AudioBuffer<float> work;                      // left, right at the base rate
    static constexpr int kChunk = 32;                   // modulation / event granularity (base rate)

    std::array<Photon::SeqEvent, Photon::Sequencer::kMaxEvents> seqEvents {};

    // MIDI mono note stack (fixed size, no allocation)
    std::array<int, 16> held {}; int numHeld = 0; bool heldAccent = false;
    int keyTranspose = 0;
    double freePpq = 0.0;
    int silentRun = 0;                                  // samples since the voice last made a sound

    // MIDI learn: CC -> parameter index; values travel to the message thread via a FIFO
    juce::Array<juce::AudioProcessorParameter*> paramList;
    std::array<std::atomic<int>, 128> ccMap;
    std::atomic<int> learnParam { -1 };
    juce::AbstractFifo ccFifo { 512 };
    std::array<std::pair<int, float>, 512> ccQueue {};

    std::atomic<bool> panicRequest { false }, seqResetRequest { false };

    // A/B
    std::array<juce::ValueTree, 2> abState;
    int abSlot = 0;

    juce::MemoryBlock importedRaw; juce::String importedName;

    std::atomic<int> skin { 0 };
    std::atomic<float> editorScale { 0.8f };
    std::atomic<float> liveCutoff { 500.f }, liveBpm { 120.f }, liveGr { 0.f };
    std::atomic<bool> liveRunning { false };
    std::atomic<bool> basicMode { false }, monitorOn { true }, scopeActive { false };
    std::atomic<int> gridPage { 0 }, monitorTarget { 0 }, stateRevision { 0 }, scopePos { 0 };
    std::array<std::atomic<float>, (size_t) kScopeSize> scope {};
    std::atomic<bool> audioSeen { false };
    std::atomic<double> preparedRate { 44100.0 };
    std::atomic<int> preparedBlock { 0 }, lastBlock { 0 };
    int presetIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhotonProcessor)
};
