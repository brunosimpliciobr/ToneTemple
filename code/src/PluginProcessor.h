#pragma once
#include "Params.h"
#include "dsp/Amp.h"
#include "dsp/Cab.h"
#include "dsp/Drives.h"
#include "dsp/Effects.h"

namespace tt
{
using Order = std::array<int, kNumBlocks>;

/** Uma cadeia completa; a ordem é livre e trocada pela interface sem travar o áudio. */
struct Chain
{
    std::array<std::unique_ptr<Block>, kNumBlocks> fx;
    std::array<Param, kNumBlocks> on;
    std::array<Delay, kNumBlocks> bypassDelay[2];
    std::array<float, kNumBlocks> fade {};
    std::atomic<juce::uint64> order { 0 };
    Buffer dry { 2, Block::maxChunk };
    float fadeStep = 0.01f;
    Cab* cab = nullptr;

    void build (APVTS&, int path, const double* bpm);
    void prepare (double sr);
    void reset();
    void process (Buffer&);
    int latency() const;
    void setOrder (const Order&);
    Order getOrder() const;
};
}

class ToneTempleProcessor : public juce::AudioProcessor
{
public:
    ToneTempleProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ToneTemple"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void setOrder (int path, const tt::Order&);
    tt::Order getOrder (int path) const { return chains[path].getOrder(); }
    bool loadIr (int path, const juce::File&);
    juce::String irName (int path) const;

    tt::APVTS apvts;

private:
    double bpm = 120.0;
    tt::Chain chains[2];
    tt::Buffer work[2];
    juce::SmoothedValue<float> inGain, outGain, mix[4]; // AL, AR, BL, BR
    tt::Param inMode, inDb, outDb, routing, level[2], pan[2], phaseB;
    bool wasDual = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToneTempleProcessor)
};
