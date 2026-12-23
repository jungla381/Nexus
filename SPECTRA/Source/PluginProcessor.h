#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"
#include <atomic>

class SpectraProcessor final : public juce::AudioProcessor {
public:
    SpectraProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SPECTRA"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    static juce::String id(int band,const char* param){ return "b"+juce::String(band+1)+"_"+param; }
    static const juce::StringArray& presets();
    void applyPreset(int);
    spectra::Settings readSettings(int) const;
    void set(int,const char*,float);
    void set(const juce::String&,float);
    bool takeFrame(std::array<float,2048>&,std::array<float,2048>&);
    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState state;
    std::array<std::atomic<float>,spectra::numBands> activity {};
    std::atomic<float> inputPeak{0},outputPeak{0},sampleRate{48000};
private:
    struct Raw {
        std::atomic<float> *enabled,*solo,*type,*route,*slope,*hz,*gain,*q,*threshold,*range,*attack,*release;
    };
    std::array<Raw,spectra::numBands> raw;
    std::atomic<float> *bypass,*output,*autoGain;
    std::array<spectra::Band,spectra::numBands> bands;
    std::array<float,2048> inputFrame{},outputFrame{};
    std::atomic<bool> frameReady{false};
    int framePosition=0;
    float compensation=1.0f, targetCompensation=1.0f, outputSmooth=1.0f;
    double rate=48000;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpectraProcessor)
};
