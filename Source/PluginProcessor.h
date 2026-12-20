#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"
#include "dsp/Voice.h"
#include "dsp/OutputStage.h"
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

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- Shared with the editor (message thread unless noted) -----------------------
    juce::AudioProcessorValueTreeState apvts;
    Photon::PatternBank bank;               // lock-free: written here, read by the audio thread
    Photon::PatternHistory history;         // bounded undo/redo of the bank
    Photon::PatternLibrary library;         // factory / 777 / imported patterns

    int  getSkin() const noexcept { return skin.load(); }
    void setSkin (int s) noexcept;
    float getEditorScale() const noexcept { return editorScale.load(); }
    void  setEditorScale (float s) noexcept { editorScale.store (juce::jlimit (0.5f, 1.5f, s)); }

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
    float lfoValue (double ppq, int rate, int shape) const noexcept;
    void handleMidi (const juce::MidiMessage&, bool seqOwnsVoice) noexcept;
    void timerCallback() override;                      // applies queued MIDI-CC values (message thread)
    void restoreKeepingTransport (const juce::ValueTree&);
    int  paramIndex (const juce::String& id) const;

    std::unique_ptr<RawParams> raw;
    Photon::dsp::Voice voice;
    Photon::dsp::OutputStage output;
    Photon::Sequencer sequencer;

    // Eco (2x) / HQ (4x): both prepared up front; latency is always reported as the
    // HQ figure and Eco is delay-compensated, so switching never changes host latency.
    std::unique_ptr<juce::dsp::Oversampling<float>> osHQ, osEco;
    std::vector<float> ecoDelay; int ecoDelayLen = 0, ecoDelayPos = 0;
    std::atomic<int> osActive { 1 };
    enum class Fade { Idle, Out, In } osFadeState = Fade::Idle;
    float osFade = 1.f, osFadeStep = 0.01f;

    juce::AudioBuffer<float> mono;
    static constexpr int kChunk = 32;                   // modulation / event granularity (base rate)

    std::array<Photon::SeqEvent, Photon::Sequencer::kMaxEvents> seqEvents {};

    // MIDI mono note stack (fixed size, no allocation)
    std::array<int, 16> held {}; int numHeld = 0; bool heldAccent = false;
    int keyTranspose = 0;
    double freePpq = 0.0;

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
    std::atomic<float> editorScale { 0.85f };
    std::atomic<float> liveCutoff { 500.f }, liveBpm { 120.f }, liveGr { 0.f };
    std::atomic<bool> liveRunning { false };
    std::atomic<double> preparedRate { 44100.0 };
    std::atomic<int> preparedBlock { 0 }, lastBlock { 0 };
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhotonProcessor)
};
