#include "PluginProcessor.h"
#include "PluginEditor.h"
namespace {
const std::array<const char*,20> ids {{"threshold","ratio","attack","release","knee","makeup","input","output","mix","lookahead","hp","link","saturation","mode","rms","autoGain","autoRelease","external","bypass","original"}};
}
KnockProcessor::State::ParameterLayout KnockProcessor::makeLayout(){
    using namespace juce; State::ParameterLayout l;
    auto add=[&](const char* id,const char* name,float lo,float hi,float d,float step=.1f,float skew=1.f,String suffix={}){
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},name,NormalisableRange<float>{lo,hi,step,skew},d,AudioParameterFloatAttributes{}.withLabel(suffix)));
    };
    auto toggle=[&](const char* id,const char* name,bool d=false){l.add(std::make_unique<AudioParameterBool>(ParameterID{id,1},name,d));};
    add("threshold","Threshold",-60,0,-18,.1f,1,"dB");add("ratio","Ratio",1,21,3,.1f,.45f,":1");
    add("attack","Attack",.01f,500,10,.01f,.3f,"ms");add("release","Release",5,5000,100,1,.3f,"ms");
    add("knee","Knee",0,24,4,.1f,1,"dB");add("makeup","Makeup",0,30,0,.1f,1,"dB");
    add("input","Input",-24,24,0,.1f,1,"dB");add("output","Output",-24,24,0,.1f,1,"dB");
    add("mix","Mix",0,100,100,.1f,1,"%");add("lookahead","Lookahead",0,20,0,.1f,1,"ms");
    add("hp","Sidechain HP",0,2000,80,1,.35f,"Hz");
    add("link","Stereo Link",0,100,100,1,1,"%");add("saturation","Saturation",0,100,0,1,1,"%");
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"mode",1},"Mode",StringArray{"CLEAN","FET STYLE","OPTICAL STYLE","BUS"},0));
    toggle("rms","RMS Detection");toggle("autoGain","Auto Gain");toggle("autoRelease","Auto Release");toggle("external","External Sidechain");toggle("bypass","Bypass");toggle("original","Listen Original");
    return l;
}
KnockProcessor::KnockProcessor()
: AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
 .withOutput("Output",juce::AudioChannelSet::stereo(),true).withInput("Sidechain",juce::AudioChannelSet::stereo(),false)),
 state(*this,nullptr,"KNOCK",makeLayout()){
    for(size_t i=0;i<ids.size();++i)values[i]=state.getRawParameterValue(ids[i]);
}
void KnockProcessor::prepareToPlay(double rate,int){
    engine.prepare(rate);
    setLatencySamples(engine.getLatency());
}
bool KnockProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto main=l.getMainInputChannelSet();
    if(main!=juce::AudioChannelSet::mono() && main!=juce::AudioChannelSet::stereo())return false;
    if(l.getMainOutputChannelSet()!=main)return false;
    const auto sc=l.getChannelSet(true,1);
    return sc.isDisabled() || sc==juce::AudioChannelSet::mono() || sc==juce::AudioChannelSet::stereo();
}
knock::Settings KnockProcessor::settings(bool forceOriginal) const noexcept {
    auto p=[&](size_t i){return values[i]->load(std::memory_order_relaxed);};
    knock::Settings s;
    s.threshold=p(0);s.ratio=p(1);s.attack=p(2);s.release=p(3);s.knee=p(4);s.makeup=p(5);
    s.input=p(6);s.output=p(7);s.mix=p(8);s.lookahead=p(9);s.detectorHP=p(10);s.link=p(11);s.saturation=p(12);
    s.mode=(int)p(13);s.rms=p(14)>.5f;s.autoGain=p(15)>.5f;s.autoRelease=p(16)>.5f;
    s.original=forceOriginal || p(18)>.5f || p(19)>.5f;return s;
}
void KnockProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){process(b,false);}
void KnockProcessor::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&){process(b,true);}
void KnockProcessor::process(juce::AudioBuffer<float>& b,bool bypass){
    juce::ScopedNoDenormals noDenormals;
    auto in=getBusBuffer(b,true,0);auto out=getBusBuffer(b,false,0);
    auto sc=getBusBuffer(b,true,1);
    const int ch=std::min({2,in.getNumChannels(),out.getNumChannels()});if(ch==0)return;
    const int scCh=sc.getNumChannels(); const bool ext=values[17]->load(std::memory_order_relaxed)>.5f && scCh>0;
    const auto s=settings(bypass);float inPeak=0,outPeak=0,grPeak=0;
    for(int i=0;i<b.getNumSamples();++i){
        std::array<float,2>x{},side{};
        for(int c=0;c<ch;++c){x[c]=in.getSample(c,i);inPeak=std::max(inPeak,std::abs(x[c]));if(ext)side[c]=sc.getSample(std::min(c,scCh-1),i);}
        const auto y=engine.process(x,side,ch,ext,s);
        for(int c=0;c<ch;++c){out.setSample(c,i,y[c]);outPeak=std::max(outPeak,std::abs(y[c]));}
        grPeak=std::max(grPeak,engine.gainReduction());
    }
    inputMeter.store(knock::db(inPeak),std::memory_order_relaxed);outputMeter.store(knock::db(outPeak),std::memory_order_relaxed);
    gainReduction.store(grPeak,std::memory_order_relaxed);
}
const juce::String KnockProcessor::getProgramName(int i){if(i<0||i>=getNumPrograms())return {};return knock::presets()[(size_t)i].name;}
void KnockProcessor::setCurrentProgram(int i){
    if(i<0||i>=getNumPrograms())return;currentProgram.store(i);auto s=knock::presets()[(size_t)i].s;
    const std::array<float,20> data{{s.threshold,s.ratio,s.attack,s.release,s.knee,s.makeup,s.input,s.output,s.mix,s.lookahead,s.detectorHP,s.link,s.saturation,(float)s.mode,s.rms?1.f:0.f,s.autoGain?1.f:0.f,s.autoRelease?1.f:0.f,0.f,0.f,0.f}};
    for(size_t j=0;j<ids.size();++j)if(auto* p=state.getParameter(ids[j])){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(data[j]));p->endChangeGesture();}
}
void KnockProcessor::getStateInformation(juce::MemoryBlock& b){auto tree=state.copyState();tree.setProperty("program",currentProgram.load(),nullptr);if(auto xml=tree.createXml())copyXmlToBinary(*xml,b);}
void KnockProcessor::setStateInformation(const void* data,int bytes){if(auto xml=getXmlFromBinary(data,bytes)){if(xml->hasTagName(state.state.getType())){auto tree=juce::ValueTree::fromXml(*xml);currentProgram.store((int)tree.getProperty("program",0));state.replaceState(tree);}}}
juce::AudioProcessorEditor* KnockProcessor::createEditor(){return new KnockEditor(*this);}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new KnockProcessor();}
