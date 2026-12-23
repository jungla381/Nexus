#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"
#include "PresetManager.h"
class VoxProcessor final : public juce::AudioProcessor {
public:
 VoxProcessor();
 ~VoxProcessor() override=default;
 void prepareToPlay(double,int) override;
 void releaseResources() override {}
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 juce::AudioProcessorEditor* createEditor() override;
 bool hasEditor() const override{return true;}
 const juce::String getName() const override{return "VOX";}
 bool acceptsMidi() const override{return false;}
 bool producesMidi() const override{return false;}
 bool isMidiEffect() const override{return false;}
 double getTailLengthSeconds() const override{return 8;}
 int getNumPrograms() override{return 1;}
 int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{}
 const juce::String getProgramName(int) override{return {};}
 void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override;
 void setStateInformation(const void*,int) override;
 juce::AudioProcessorParameter* getBypassParameter() const override;
 vox::Values values() const;
 void apply(const vox::Values&, bool respectLocks);
 void setOne(size_t,float);
 void loadPreset(size_t);
 void autoMix();
 void compareAB();
 void undo(){undoManager.undo();}
 void redo(){undoManager.redo();}
 juce::UndoManager undoManager;
 juce::AudioProcessorValueTreeState state;
 vox::Engine engine;
 std::array<bool,vox::Count> locks{};
 int selectedPreset=0;
 bool slotB=false;
private:
 static juce::AudioProcessorValueTreeState::ParameterLayout layout();
 std::array<std::atomic<float>*,vox::Count> raw{};
 vox::Values other=vox::defaults();
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoxProcessor)
};
