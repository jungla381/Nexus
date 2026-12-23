#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Dynamics.h"
#include "PresetManager.h"

class KnockProcessor final : public juce::AudioProcessor {
public:
    using State = juce::AudioProcessorValueTreeState;
    KnockProcessor();
    ~KnockProcessor() override = default;
    const juce::String getName() const override { return "KNOCK"; }
    void prepareToPlay(double,int) override;
    void releaseResources() override { engine.reset(); }
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    double getTailLengthSeconds() const override { return .020; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    int getNumPrograms() override { return (int)knock::presets().size(); }
    int getCurrentProgram() override { return currentProgram.load(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override;
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
    knock::Settings settings(bool forceOriginal=false) const noexcept;
    std::atomic<float> inputMeter{-120.f},outputMeter{-120.f},gainReduction{0};
    State state;
private:
    static State::ParameterLayout makeLayout();
    std::atomic<int> currentProgram{0};
    knock::Dynamics engine;
    std::array<std::atomic<float>*,20> values{};
    void process(juce::AudioBuffer<float>&, bool);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KnockProcessor)
};
