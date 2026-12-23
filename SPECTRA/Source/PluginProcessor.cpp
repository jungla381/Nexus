#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PresetManager.h"

using namespace juce;
using namespace spectra;
AudioProcessorValueTreeState::ParameterLayout SpectraProcessor::layout(){
    AudioProcessorValueTreeState::ParameterLayout p;
    auto floating=[&](String id,String name,float lo,float hi,float d,float skew=1.f){
      p.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},name,NormalisableRange<float>(lo,hi,0.0f,skew),d));
    };
    p.add(std::make_unique<AudioParameterBool>(ParameterID{"bypass",1},"Bypass",false));
    p.add(std::make_unique<AudioParameterBool>(ParameterID{"autoGain",1},"Auto gain",false));
    floating("output","Output gain",-24,24,0);
    for(int i=0;i<numBands;++i){
      auto name="Band "+String(i+1)+" ";
      auto make=[i](const char* key){ return id(i,key); };
      p.add(std::make_unique<AudioParameterBool>(ParameterID{make("enabled"),1},name+"Enable",false));
      p.add(std::make_unique<AudioParameterBool>(ParameterID{make("solo"),1},name+"Solo",false));
      p.add(std::make_unique<AudioParameterChoice>(ParameterID{make("type"),1},name+"Type",StringArray{"Bell","Low Shelf","High Shelf","Low Cut","High Cut","Notch","Band Pass"},0));
      p.add(std::make_unique<AudioParameterChoice>(ParameterID{make("route"),1},name+"Channel",StringArray{"Stereo","Mid","Side","Left","Right"},0));
      p.add(std::make_unique<AudioParameterChoice>(ParameterID{make("slope"),1},name+"Slope",StringArray{"6 dB","12 dB","24 dB","48 dB","96 dB"},1));
      floating(make("freq"),name+"Frequency",10,30000,1000,0.24f);
      floating(make("gain"),name+"Gain",-30,30,0);
      floating(make("q"),name+"Q",0.1f,40,0.707f,0.35f);
      floating(make("threshold"),name+"Dynamic threshold",-72,0,-24);
      floating(make("range"),name+"Dynamic range",-30,30,0);
      floating(make("attack"),name+"Attack",0.1f,500,20,0.35f);
      floating(make("release"),name+"Release",1,5000,120,0.35f);
    }
    return p;
}
SpectraProcessor::SpectraProcessor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)),state(*this,&undo,"SpectraState",layout()){
    for(int i=0;i<numBands;++i){
        auto get=[&](const char* x){return state.getRawParameterValue(id(i,x));};
        raw[i]={get("enabled"),get("solo"),get("type"),get("route"),get("slope"),get("freq"),get("gain"),get("q"),get("threshold"),get("range"),get("attack"),get("release")};
    }
    bypass=state.getRawParameterValue("bypass"); output=state.getRawParameterValue("output"); autoGain=state.getRawParameterValue("autoGain");
}
Settings SpectraProcessor::readSettings(int i) const {
    const auto& p=raw[size_t(i)]; Settings s;
    s.enabled=p.enabled->load()>0.5f;s.solo=p.solo->load()>0.5f;s.type=(int)p.type->load();s.route=(int)p.route->load();
    s.slope=(int)p.slope->load();s.hz=p.hz->load();s.gain=p.gain->load();s.q=p.q->load();
    s.threshold=p.threshold->load();s.range=p.range->load();s.attack=p.attack->load();s.release=p.release->load();
    return s;
}
void SpectraProcessor::prepareToPlay(double sr,int){
    rate=sr;sampleRate.store((float)sr);compensation=targetCompensation=outputSmooth=1;
    for(auto& b:bands)b.prepare(sr);
}
bool SpectraProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto o=l.getMainOutputChannelSet();return (o==AudioChannelSet::mono()||o==AudioChannelSet::stereo())&&o==l.getMainInputChannelSet();
}
void SpectraProcessor::processBlock(AudioBuffer<float>& b,MidiBuffer&){
    ScopedNoDenormals noDenormals;
    const auto n=b.getNumSamples(); if(n==0||b.getNumChannels()==0)return;
    const bool mono=b.getNumChannels()==1;
    auto* l=b.getWritePointer(0);auto* r=mono?nullptr:b.getWritePointer(1);
    bool off=bypass->load()>0.5f,solo=false;
    for(int i=0;i<numBands;++i){
       auto s=readSettings(i); if(s.enabled&&s.solo){ if(solo)s.solo=false;else solo=true; }
       bands[size_t(i)].update(s);
    }
    const float out=float(toLinear(output->load())),co=std::exp(-1.f/float(rate*0.05));
    double inSum=0,outSum=0;float inPeak=0,oPeak=0;
    for(int j=0;j<n;++j){
       float a=l[j],c=mono?a:r[j];const float in=(a+c)*0.5f;
       inPeak=std::max(inPeak,std::max(std::abs(a),std::abs(c)));inSum+=0.5*(a*a+c*c);
       if(!off)for(auto& filter:bands) filter.process(a,c,mono,solo);
       outSum+=0.5*(a*a+c*c);compensation=co*compensation+(1-co)*targetCompensation;
       outputSmooth=co*outputSmooth+(1-co)*out;const float scale=off?1.f:outputSmooth*compensation;
       a*=scale;c*=scale;l[j]=a;if(r)r[j]=c;
       oPeak=std::max(oPeak,std::max(std::abs(a),std::abs(c)));
       if(!frameReady.load(std::memory_order_acquire)){
          inputFrame[size_t(framePosition)]=in;outputFrame[size_t(framePosition)]=(a+c)*0.5f;
          if(++framePosition==2048){framePosition=0;frameReady.store(true,std::memory_order_release);}
       }
    }
    auto target=1.f;
    if(!off&&!solo&&autoGain->load()>0.5f&&inSum>n*1e-8&&outSum>n*1e-8)
      target=std::clamp(float(std::sqrt(inSum/outSum)),0.25f,4.f);
    float decay=std::pow(co,(float)n);
    targetCompensation=target;
    inputPeak.store(std::max(inPeak,inputPeak.load()*decay));outputPeak.store(std::max(oPeak,outputPeak.load()*decay));
    for(int i=0;i<numBands;++i) activity[size_t(i)].store((float)bands[size_t(i)].dynamicGain());
}
bool SpectraProcessor::takeFrame(std::array<float,2048>& in,std::array<float,2048>& out){
    if(!frameReady.load(std::memory_order_acquire))return false;
    in=inputFrame;out=outputFrame;frameReady.store(false,std::memory_order_release);return true;
}
void SpectraProcessor::set(const String& key,float x){
    if(auto* p=state.getParameter(key)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(x));p->endChangeGesture();}
}
void SpectraProcessor::set(int i,const char* key,float x){set(id(i,key),x);}
const StringArray& SpectraProcessor::presets(){
    static const StringArray names=[](){StringArray a;for(auto& p:spectra::presets) a.add(p.name);return a;}();return names;
}
void SpectraProcessor::applyPreset(int index){
    if(index<0||index>=int(std::size(spectra::presets)))return;
    undo.beginNewTransaction("Load preset");
    auto& p=spectra::presets[index];
    for(int i=0;i<numBands;++i){
       set(i,"enabled",0);set(i,"solo",0);set(i,"range",0);set(i,"threshold",-24);set(i,"attack",20);set(i,"release",120);set(i,"route",0);set(i,"slope",1);
       if(i<p.count){set(i,"type",float(p.b[i].type));set(i,"freq",p.b[i].freq);set(i,"gain",p.b[i].gain);set(i,"q",p.b[i].q);set(i,"enabled",1);}
    }
    set("bypass",0);set("autoGain",0);set("output",0);
}
void SpectraProcessor::getStateInformation(MemoryBlock& d){auto xml=state.copyState().createXml();copyXmlToBinary(*xml,d);}
void SpectraProcessor::setStateInformation(const void* d,int n){auto xml=getXmlFromBinary(d,n);if(xml&&xml->hasTagName(state.state.getType()))state.replaceState(ValueTree::fromXml(*xml));}
AudioProcessorEditor* SpectraProcessor::createEditor(){return new SpectraEditor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new SpectraProcessor();}
