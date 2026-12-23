#include "PluginProcessor.h"
#include "PluginEditor.h"
juce::AudioProcessorValueTreeState::ParameterLayout VoxProcessor::layout(){
 juce::AudioProcessorValueTreeState::ParameterLayout l;
 for(const auto& d:vox::defs){
  if(d.isSwitch)l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID(d.id,1),d.name,d.init>.5f));
  else l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(d.id,1),d.name,juce::NormalisableRange<float>(d.lo,d.hi,d.step,d.skew),d.init));
 }
 return l;
}
VoxProcessor::VoxProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,&undoManager,"VOX",layout()){
 for(size_t i=0;i<raw.size();++i)raw[i]=state.getRawParameterValue(vox::defs[i].id);
}
bool VoxProcessor::isBusesLayoutSupported(const BusesLayout& l)const{
 auto out=l.getMainOutputChannelSet();return (out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo())&&out==l.getMainInputChannelSet();
}
void VoxProcessor::prepareToPlay(double rate,int){engine.prepare(rate,getTotalNumInputChannels());setLatencySamples(0);}
vox::Values VoxProcessor::values()const{vox::Values v{};for(size_t i=0;i<raw.size();++i)v[i]=raw[i]->load(std::memory_order_relaxed);return v;}
void VoxProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){
 juce::ScopedNoDenormals no;
 for(int i=getTotalNumInputChannels();i<b.getNumChannels();++i)b.clear(i,0,b.getNumSamples());
 engine.process(b.getArrayOfWritePointers(),b.getNumChannels(),b.getNumSamples(),values());
}
void VoxProcessor::setOne(size_t i,float v){
 if(auto* p=state.getParameter(vox::defs[i].id)){
  p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(vox::clamp(v,vox::defs[i].lo,vox::defs[i].hi)));p->endChangeGesture();
 }
}
void VoxProcessor::apply(const vox::Values& v,bool respectLocks){
 undoManager.beginNewTransaction("VOX settings");
 for(size_t i=0;i<v.size();++i)if(!respectLocks||!locks[i])setOne(i,v[i]);
}
void VoxProcessor::loadPreset(size_t index){selectedPreset=int(std::min(index,vox::presets.size()-1));apply(vox::presetValues(size_t(selectedPreset)),false);}
void VoxProcessor::autoMix(){if(engine.analysis.state.load()!=3)return;auto v=vox::adapt(vox::presetValues(size_t(selectedPreset)),engine.analysis);apply(v,true);engine.analysis.state.store(0);}
void VoxProcessor::compareAB(){auto now=values();apply(other,false);other=now;slotB=!slotB;}
juce::AudioProcessorParameter* VoxProcessor::getBypassParameter()const{return state.getParameter(vox::defs[vox::Bypass].id);}
void VoxProcessor::getStateInformation(juce::MemoryBlock& b){
 auto tree=state.copyState();tree.setProperty("preset",selectedPreset,nullptr);tree.setProperty("slotB",slotB,nullptr);
 juce::String lockString;juce::StringArray otherValues;
 for(size_t i=0;i<locks.size();++i){lockString+=locks[i]?"1":"0";otherValues.add(juce::String(other[i],5));}
 tree.setProperty("locks",lockString,nullptr);tree.setProperty("other",otherValues.joinIntoString(","),nullptr);
 if(auto xml=tree.createXml())copyXmlToBinary(*xml,b);
}
void VoxProcessor::setStateInformation(const void* data,int n){
 if(auto xml=getXmlFromBinary(data,n))if(xml->hasTagName(state.state.getType())){
  auto t=juce::ValueTree::fromXml(*xml);selectedPreset=juce::jlimit(0,int(vox::presets.size()-1),int(t.getProperty("preset",0)));slotB=bool(t.getProperty("slotB",false));
  auto lockString=t.getProperty("locks",{}).toString();auto otherValues=juce::StringArray::fromTokens(t.getProperty("other",{}).toString(),",","");
  for(size_t i=0;i<locks.size();++i){locks[i]=int(i)<lockString.length()&&lockString[int(i)]=='1';if(int(i)<otherValues.size())other[i]=otherValues[int(i)].getFloatValue();}
  state.replaceState(t);
 }
}
juce::AudioProcessorEditor* VoxProcessor::createEditor(){return new VoxEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new VoxProcessor();}
