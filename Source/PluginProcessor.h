#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Parameters.h"
#include "dsp/Voice.h"
#include "seq/Sequencer.h"

class PhotonProcessor final : public juce::AudioProcessor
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
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- Shared with the editor ----------------------------------------------------
    juce::AudioProcessorValueTreeState apvts;
    Photon::PatternBank bank;

    int  getSkin() const noexcept { return skin.load(); }
    void setSkin (int s) noexcept { skin.store (juce::jlimit (0, 2, s)); }
    int  getPlayingStep() const noexcept   { return sequencer.uiStep.load(); }
    int  getPlayingPattern() const noexcept{ return sequencer.uiPattern.load(); }
    float getLiveCutoff() const noexcept   { return liveCutoff.load(); }
    float getHostBpm() const noexcept      { return liveBpm.load(); }
    bool isSeqRunning() const noexcept     { return liveRunning.load(); }
    void bumpRemixSeed() noexcept          { sequencer.remixSeed.fetch_add (1); }

private:
    struct RawParams;                                   // cached std::atomic<float>* pointers
    void cacheParams();
    void readParams (Photon::dsp::VoiceParams&, Photon::SeqSettings&, int& lfoRate, int& lfoShape) const noexcept;
    float lfoValue (double ppq, int rate, int shape) const noexcept;
    void handleMidi (const juce::MidiMessage&, bool seqOwnsVoice) noexcept;

    std::unique_ptr<RawParams> raw;
    Photon::dsp::Voice voice;
    Photon::Sequencer sequencer;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> mono;

    static constexpr int kOsFactorLog2 = 2;            // 4x
    static constexpr int kChunk = 32;                   // modulation / event granularity (base rate)

    std::array<Photon::SeqEvent, Photon::Sequencer::kMaxEvents> seqEvents {};

    // MIDI mono note stack (fixed size, no allocation)
    std::array<int, 16> held {}; int numHeld = 0; bool heldAccent = false;
    int keyTranspose = 0;
    double freePpq = 0.0;

    std::atomic<int> skin { 0 };
    std::atomic<float> liveCutoff { 500.f }, liveBpm { 120.f };
    std::atomic<bool> liveRunning { false };
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PhotonProcessor)
};
