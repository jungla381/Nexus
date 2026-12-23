#pragma once
#include "PluginProcessor.h"
class VoxEditor final:public juce::AudioProcessorEditor,private juce::Timer {
public:
 explicit VoxEditor(VoxProcessor&);
 ~VoxEditor() override;
 void paint(juce::Graphics&) override;
 void resized() override;
private:
 class Style:public juce::LookAndFeel_V4{
 public:
  Style();
  void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
 };
 struct Control:public juce::Component{
  Control(VoxProcessor&,size_t);
  void resized() override;
  void paint(juce::Graphics&) override;
  juce::Slider slider;juce::ToggleButton toggle,lock;juce::Label label;
  std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttach;
  std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> toggleAttach;
  bool isSwitch=false;
 };
 void timerCallback() override;
 void chooseGroup(int);
 void paintMeter(juce::Graphics&,juce::Rectangle<int>,float,const juce::String&);
 VoxProcessor& processor;Style style;
 juce::ComboBox presetBox;
 juce::TextButton autoButton{"AUTO MIX"},ab{"A / B"},undo{"Undo"},redo{"Redo"};
 juce::Label status,presetLabel;
 juce::ToggleButton original{"Original"};
 std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> originalAttach;
 std::array<std::unique_ptr<juce::TextButton>,vox::GroupCount> groupButtons;
 std::array<std::unique_ptr<Control>,vox::Count> controls;
 juce::Rectangle<int> visual,controlsRect,meterRect;
 std::array<float,120> history{};
 int historyPos=0,group=vox::Compressor;
 float in=0,out=0,gr=0;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoxEditor)
};
