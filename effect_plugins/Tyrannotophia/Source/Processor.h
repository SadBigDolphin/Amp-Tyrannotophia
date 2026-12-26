#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Cabinet.h"

namespace tyr
{
class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    juce::AudioProcessorValueTreeState state;
    std::atomic<float> inputPeak{0}, outputPeak{0}, gateLevel{0};
    void applyPreset(int);
    int presetIndex() const;
    bool loadIR(const juce::File&);
    juce::String irName() const;
    void prepareToPlay(double,int) override;
    void reset() override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return .65; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
private:
    std::array<std::atomic<float>*,Param::count> raw{};
    std::array<juce::SmoothedValue<float>,Param::count> ramps;
    std::vector<Values> curves;
    int capacity=0, prime=0;
    float rate=48000;
    Head native{0}, standard{2}, ultra{3};
    Gate gates[2];
    Delay dry;
    Cabinet cabinet;
    juce::AudioBuffer<float> signal, envelope;
    juce::CriticalSection irLock;
    Values targets() const;
    void render(juce::AudioBuffer<float>&,bool);
    void processChunk(Block);
    void change(Param,float);
};
}
