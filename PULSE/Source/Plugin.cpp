#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
using namespace juce;
using Layout=AudioProcessorValueTreeState::ParameterLayout;
using APVTS=AudioProcessorValueTreeState;
static Layout makeParameters(){
 Layout p;
 auto f=[&](String id,String n,float lo,float hi,float d,float step=.01f){p.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},n,NormalisableRange<float>(lo,hi,step),d));};
 auto c=[&](String id,String n,StringArray choices,int d){p.add(std::make_unique<AudioParameterChoice>(ParameterID{id,1},n,choices,d));};
 auto b=[&](String id,String n,bool d){p.add(std::make_unique<AudioParameterBool>(ParameterID{id,1},n,d));};
 c("mode","Mode",{"SYNC","MIDI","AUDIO"},0);
 c("division","Division",{"1/32","1/16","1/8","1/4","1/2","1 bar","2 bars","4 bars","1/8 dotted","1/4 dotted","1/8 triplet","1/4 triplet"},3);
 StringArray presets;for(auto n:pulse::names)presets.add(n);c("preset","Shape",presets,0);
 c("band","Band",{"Full band","Low band","Custom multiband"},0);
 f("mix","Mix",0,100,100,1); f("depth","Depth",0,100,100,1);f("speed","Speed",.25f,4,1);
 f("phase","Phase",0,100,0,1);f("offset","Offset",-50,50,0,1);f("attack","Attack ms",.1f,100,2);f("release","Release ms",.1f,200,4);f("smooth","Smoothness",0,100,65,1);
 f("out","Output dB",-24,12,0);f("low","Low crossover Hz",30,500,130,1);f("high","High crossover Hz",600,10000,2200,1);
 f("lowDepth","Low depth",0,100,100,1);f("midDepth","Mid depth",0,100,50,1);f("highDepth","High depth",0,100,0,1);
 f("threshold","Trigger threshold dB",-60,0,-24);f("sensitivity","Sensitivity dB",-24,24,0);f("hold","Hold ms",0,500,35,1);f("filter","Detector lowpass Hz",50,12000,500,1);
 f("detAttack","Detector attack ms",.1f,100,1);f("detRelease","Detector release ms",1,500,25);
 f("note","MIDI note (-1 any)",-1,127,-1,1);f("channel","MIDI channel (0 any)",0,16,0,1);
 b("retrigger","Retrigger",true);b("gate","MIDI gate",false);b("bypass","Bypass",false);b("custom","Custom curve",false);b("invert","Invert",false);
 for(int i=0;i<16;++i)f("point"+String(i),"Curve "+String(i+1),0,1,pulse::preset(0,i==15?.99999f:i/15.f),.001f);
 return p;
}
class Editor;
class Processor final:public AudioProcessor {
public:
 Processor():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true).withInput("Sidechain",AudioChannelSet::stereo(),false)),state(*this,nullptr,"PULSE",makeParameters()){for(int i=0;i<16;++i)pointParams[size_t(i)]=state.getRawParameterValue("point"+String(i));}
 APVTS state;
 std::atomic<float> position{0}, inPeak{0},outPeak{0},sidePeak{0}, reduction{0}, tempo{120};
 std::atomic<bool> sideAvailable{false};
 std::array<std::atomic<float>,128> inWave{},outWave{};
 std::atomic<int> waveIndex{0};
 float val(const String&id)const{return state.getRawParameterValue(id)->load();}
 void set(const String&id,float v){if(auto* p=state.getParameter(id)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(v));p->endChangeGesture();}}
 const String getName()const override{return "PULSE";}
 bool acceptsMidi()const override{return true;} bool producesMidi()const override{return false;} bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 0;}
 bool isBusesLayoutSupported(const BusesLayout& layouts)const override{
 auto o=layouts.getMainOutputChannelSet();auto i=layouts.getMainInputChannelSet();auto s=layouts.getChannelSet(true,1);
 return (o==AudioChannelSet::mono()||o==AudioChannelSet::stereo())&&o==i&&(s.isDisabled()||s==AudioChannelSet::mono()||s==AudioChannelSet::stereo());
 }
 void prepareToPlay(double sr,int)override{rate=std::max(1.,sr);running=0;triggerPhase=1;env=0;detLP.fill(0);gainSm=1;holdLeft=0;wasHigh=false;held=false;for(auto& x:split)x.reset();}
 void releaseResources()override{}
 void processBlock(AudioBuffer<float>& buffer,MidiBuffer& midi)override{
  ScopedNoDenormals no;
  auto main=getBusBuffer(buffer,true,0);auto output=getBusBuffer(buffer,false,0);auto side=getBusBuffer(buffer,true,1);
  auto channels=std::min(main.getNumChannels(),output.getNumChannels());const int n=output.getNumSamples();if(n<=0||channels<=0)return;
  const int mode=int(val("mode")),band=int(val("band")),preset=int(val("preset"));
  constexpr float lengths[]={.125f,.25f,.5f,1,2,4,8,16,.75f,1.5f,1.f/3,2.f/3};
  float length=lengths[std::clamp(int(val("division")),0,11)]/val("speed");
  double bpm=120,ppq=running;bool sync=false;
  if(auto* ph=getPlayHead()){if(auto pos=ph->getPosition()){if(auto b=pos->getBpm())bpm=std::clamp(*b,20.,400.);if(auto p=pos->getPpqPosition()){ppq=*p;sync=pos->getIsPlaying();}}}
  if(!std::isfinite(bpm))bpm=120;
  if(!std::isfinite(ppq))ppq=running;
  tempo.store(float(bpm));double beatStep=bpm/(60.*rate);float phaseStep=float(beatStep/length);
  float phaseShift=(val("phase")+val("offset"))*.01f,mix=val("mix")*.01f,depth=val("depth")*.01f;
  bool bypass=val("bypass")>.5f,custom=val("custom")>.5f,invert=val("invert")>.5f,retrigger=val("retrigger")>.5f,gate=val("gate")>.5f;
  int note=int(val("note")),channel=int(val("channel"));float smooth=val("smooth")*.01f, out=pulse::db(val("out"));
  const float a=pulse::coeff(val("low"),rate),b=pulse::coeff(val("high"),rate),detC=pulse::coeff(val("filter"),rate);
  auto ga=pulse::timeCoeff(val("attack"),rate),gr=pulse::timeCoeff(val("release"),rate),da=pulse::timeCoeff(val("detAttack"),rate),dr=pulse::timeCoeff(val("detRelease"),rate);
  float th=pulse::db(val("threshold")-val("sensitivity"));int holdSamples=int(val("hold")*.001*rate);
  std::array<float,3> depths{val("lowDepth")*.01f,val("midDepth")*.01f,val("highDepth")*.01f};
  std::array<float,16> points;for(int j=0;j<16;++j)points[size_t(j)]=pointParams[size_t(j)]->load();
  bool hasSide=side.getNumChannels()>0;sideAvailable.store(hasSide);
  auto event=midi.begin();const auto end=midi.end();float ip=0,op=0,sp=0,phase=0;
  for(int i=0;i<n;++i){
   while(event!=end&&(*event).samplePosition<=i){auto eventData=*event;if(eventData.numBytes!=3){++event;continue;}auto msg=eventData.getMessage();if(mode==1&&(channel==0||msg.getChannel()==channel)&&(note<0||msg.getNoteNumber()==note)){if(msg.isNoteOn()){if(retrigger||triggerPhase>=1)triggerPhase=0;held=true;}else if(msg.isNoteOff())held=false;}++event;}
   float sc=0,detected=0;for(int ch=0;ch<side.getNumChannels();++ch){auto sv=pulse::finite(side.getSample(ch,i));sc=std::max(sc,std::abs(sv));auto& low=detLP[size_t(ch)];low+=(sv-low)*detC;detected=std::max(detected,std::abs(low));}sp=std::max(sp,sc);
   float ec=detected>env?da:dr;env=ec*env+(1-ec)*detected;
   bool high=env>th;if(holdLeft>0)--holdLeft;
   if(mode==2&&hasSide&&high&&!wasHigh&&holdLeft==0){if(retrigger||triggerPhase>=1)triggerPhase=0;holdLeft=holdSamples;}
   wasHigh=high;
   bool active=mode==0||triggerPhase<1;
   if(mode==1&&gate&&!held)active=false;
   phase=mode==0?pulse::wrap(float((sync?ppq+i*beatStep:running+i*beatStep)/length)+phaseShift):pulse::wrap(triggerPhase+phaseShift);
   float shape=active?(custom?pulse::curve(points,phase,smooth):pulse::preset(preset,phase)):1.f;
   if(invert&&active)shape=1-shape;
   float target=bypass?1.f:pulse::gain(shape,depth,mix);float gc=target<gainSm?ga:gr;gainSm=gc*gainSm+(1-gc)*target;
   if(mode!=0)triggerPhase=std::min(1.f,triggerPhase+phaseStep);
   float x0=0,y0=0;
   for(int ch=0;ch<channels;++ch){float x=pulse::finite(main.getSample(ch,i));auto bands=split[size_t(ch)].process(x,a,b);float y=x*gainSm;
    if(band==1)y=bands[0]*gainSm+bands[1]+bands[2];else if(band==2)y=bands[0]*(1-(1-gainSm)*depths[0])+bands[1]*(1-(1-gainSm)*depths[1])+bands[2]*(1-(1-gainSm)*depths[2]);
    y=pulse::finite(y*(bypass?1:out));output.setSample(ch,i,y);ip=std::max(ip,std::abs(x));op=std::max(op,std::abs(y));if(ch==0){x0=x;y0=y;}
   }
   if((sampleCounter++%64)==0){auto wi=waveIndex.load(std::memory_order_relaxed);inWave[size_t(wi)].store(x0,std::memory_order_relaxed);outWave[size_t(wi)].store(y0,std::memory_order_relaxed);waveIndex.store((wi+1)%128,std::memory_order_relaxed);}
  }
  running+=n*beatStep; if(sync)running=ppq+n*beatStep;
  if(running>1000000)running=std::fmod(running,16.);
  position.store(phase);inPeak.store(ip);outPeak.store(op);sidePeak.store(sp);reduction.store(1-gainSm);midi.clear();
 }
 bool hasEditor()const override{return true;} AudioProcessorEditor* createEditor()override;
 int getNumPrograms()override{return 20;}int getCurrentProgram()override{return int(val("preset"));}
 void setCurrentProgram(int i)override{set("preset",float(std::clamp(i,0,19)));set("custom",0);}
 const String getProgramName(int i)override{return pulse::names[size_t(std::clamp(i,0,19))];}
 void changeProgramName(int,const String&)override{}
 void getStateInformation(MemoryBlock& dest)override{if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,dest);}
 void setStateInformation(const void* data,int bytes)override{if(auto xml=getXmlFromBinary(data,bytes))if(xml->hasTagName(state.state.getType()))state.replaceState(ValueTree::fromXml(*xml));}
private:
 double rate=44100,running=0;float triggerPhase=1,env=0,gainSm=1;std::array<float,2> detLP{};std::array<std::atomic<float>*,16> pointParams{};int holdLeft=0;bool wasHigh=false,held=false;unsigned sampleCounter=0;std::array<pulse::Split,2> split;
};
class Graph final:public Component,private Timer {
public:
 explicit Graph(Processor& p):proc(p){startTimerHz(30);}
 void paint(Graphics& g)override{
  auto r=getLocalBounds().toFloat().reduced(12);g.setColour(Colour(0xff171b24));g.fillRoundedRectangle(r,10);
  auto plot=r.reduced(20,25);g.setColour(Colour(0xff303642));for(int i=0;i<=8;++i){auto x=plot.getX()+plot.getWidth()*i/8;g.drawVerticalLine(int(x),plot.getY(),plot.getBottom());}for(int i=0;i<=4;++i){auto y=plot.getY()+plot.getHeight()*i/4;g.drawHorizontalLine(int(y),plot.getX(),plot.getRight());}
  auto xy=[&](float x,float y){return Point<float>{plot.getX()+x*plot.getWidth(),plot.getBottom()-y*plot.getHeight()};};
  Path input,output,shape;std::array<float,16> points;for(int j=0;j<16;++j)points[size_t(j)]=proc.val("point"+String(j));bool custom=proc.val("custom")>.5f;int wi=proc.waveIndex.load();
  for(int j=0;j<128;++j){float x=j/127.f;int index=(wi+j)%128;auto a=xy(x,.5f+.45f*pulse::clip(proc.inWave[size_t(index)].load(),-1,1));auto b=xy(x,.5f+.45f*pulse::clip(proc.outWave[size_t(index)].load(),-1,1));float curve=custom?pulse::curve(points,x,proc.val("smooth")*.01f):pulse::preset(int(proc.val("preset")),std::min(.99999f,x));if(proc.val("invert")>.5f)curve=1-curve;auto c=xy(x,curve);if(j==0){input.startNewSubPath(a);output.startNewSubPath(b);shape.startNewSubPath(c);}else{input.lineTo(a);output.lineTo(b);shape.lineTo(c);}}
  g.setColour(Colour(0x807d8596));g.strokePath(input,PathStrokeType(1));g.setColour(Colour(0xff8a66ff));g.strokePath(output,PathStrokeType(1.3f));g.setColour(Colour(0xff39f7d0));g.strokePath(shape,PathStrokeType(2.5f));
  if(custom){for(int i=0;i<16;++i){auto c=xy(i/15.f,points[size_t(i)]);g.fillEllipse(c.x-3,c.y-3,6,6);}}
  auto play=xy(proc.position.load(),0);g.setColour(Colours::white.withAlpha(.7f));g.drawVerticalLine(int(play.x),plot.getY(),plot.getBottom());
  g.setColour(Colours::white);g.setFont(12.f);g.drawText("INPUT  /  OUTPUT  /  GAIN SHAPE     •     Drag to edit",r.withHeight(24),Justification::centred);
 }
 void mouseDown(const MouseEvent& e)override{if(proc.val("custom")<.5f){for(int i=0;i<16;++i)proc.set("point"+String(i),pulse::preset(int(proc.val("preset")),std::min(.99999f,i/15.f)));proc.set("custom",1);}mouseDrag(e);}
 void mouseDrag(const MouseEvent& e)override{auto plot=getLocalBounds().toFloat().reduced(12).reduced(20,25);int i=std::clamp(int(std::round((e.position.x-plot.getX())/plot.getWidth()*15)),0,15);proc.set("point"+String(i),pulse::clip((plot.getBottom()-e.position.y)/plot.getHeight()));}
private:Processor& proc;void timerCallback()override{repaint();}
};
class Editor final:public AudioProcessorEditor,private Timer{
 Processor& p;Graph graph;Label title,status;TextButton reset{"Reset curve"}, ab{"A/B"};ValueTree other;bool alternate=false;
 struct Knob{Label label;Slider slider;std::unique_ptr<APVTS::SliderAttachment> attachment;};
 struct Choice{Label label;ComboBox box;std::unique_ptr<APVTS::ComboBoxAttachment> attachment;};
 struct Switch{ToggleButton button;std::unique_ptr<APVTS::ButtonAttachment> attachment;};
 std::vector<std::unique_ptr<Knob>> knobs;std::vector<std::unique_ptr<Choice>> choices;std::vector<std::unique_ptr<Switch>> switches;
public:
 explicit Editor(Processor& proc):AudioProcessorEditor(proc),p(proc),graph(proc){
  setResizable(true,true);setResizeLimits(720,650,1600,1200);setSize(950,760);setLookAndFeel(&skin);
  skin.setColour(Slider::rotarySliderFillColourId,Colour(0xff39f7d0));skin.setColour(Slider::rotarySliderOutlineColourId,Colour(0xff303642));skin.setColour(ComboBox::backgroundColourId,Colour(0xff232936));skin.setColour(TextButton::buttonColourId,Colour(0xff253142));
  title.setText("NEXUS STUDIO     /     PULSE",dontSendNotification);title.setFont(Font(FontOptions(24.f,Font::bold)));addAndMakeVisible(title);addAndMakeVisible(graph);addAndMakeVisible(status);addAndMakeVisible(reset);addAndMakeVisible(ab);
  reset.onClick=[this]{p.set("custom",0);};ab.onClick=[this]{auto current=p.state.copyState();if(other.isValid())p.state.replaceState(other);other=current;alternate=!alternate;ab.setButtonText(alternate?"B / A":"A / B");};
  for(auto id:{"mode","division","preset","band"}){auto item=std::make_unique<Choice>();auto* parameter=dynamic_cast<AudioParameterChoice*>(p.state.getParameter(id));item->label.setText(parameter->getName(64),dontSendNotification);item->box.addItemList(parameter->choices,1);addAndMakeVisible(item->label);addAndMakeVisible(item->box);item->attachment=std::make_unique<APVTS::ComboBoxAttachment>(p.state,id,item->box);choices.push_back(std::move(item));}
  for(auto id:{"mix","depth","speed","phase","offset","attack","release","smooth","out","low","high","lowDepth","midDepth","highDepth","threshold","sensitivity","hold","filter","detAttack","detRelease","note","channel"}){auto item=std::make_unique<Knob>();item->label.setText(p.state.getParameter(id)->getName(64),dontSendNotification);item->label.setJustificationType(Justification::centred);item->label.setFont(Font(FontOptions(12.f)));item->slider.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);item->slider.setTextBoxStyle(Slider::TextBoxBelow,false,64,18);addAndMakeVisible(item->label);addAndMakeVisible(item->slider);item->attachment=std::make_unique<APVTS::SliderAttachment>(p.state,id,item->slider);knobs.push_back(std::move(item));}
  for(auto id:{"retrigger","gate","bypass","custom","invert"}){auto item=std::make_unique<Switch>();item->button.setButtonText(p.state.getParameter(id)->getName(64));addAndMakeVisible(item->button);item->attachment=std::make_unique<APVTS::ButtonAttachment>(p.state,id,item->button);switches.push_back(std::move(item));}
  resized();startTimerHz(12);
 }
 ~Editor()override{setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{g.fillAll(Colour(0xff101219));}
 void resized()override{
  auto r=getLocalBounds().reduced(12);auto head=r.removeFromTop(38);title.setBounds(head.removeFromLeft(head.getWidth()-155));ab.setBounds(head.removeFromLeft(65).reduced(3));reset.setBounds(head.reduced(3));auto top=r.removeFromTop(48);
  for(size_t i=0;i<choices.size();++i){auto& c=choices[i];auto x=top.removeFromLeft(top.getWidth()/int(choices.size()-i)).reduced(4);c->label.setBounds(x.removeFromTop(17));c->box.setBounds(x);}
  status.setBounds(r.removeFromBottom(30));auto bottom=r.removeFromBottom(35);for(size_t i=0;i<switches.size();++i)switches[i]->button.setBounds(bottom.removeFromLeft(bottom.getWidth()/int(switches.size()-i)));
  auto kd=r.removeFromBottom(int(r.getHeight()*.57f));graph.setBounds(r);const int rows=3,cols=8, h=kd.getHeight()/rows,w=kd.getWidth()/cols;
  for(size_t i=0;i<knobs.size();++i){auto x=Rectangle<int>(kd.getX()+int(i%cols)*w,kd.getY()+int(i/cols)*h,w,h).reduced(2);knobs[i]->label.setBounds(x.removeFromTop(18));knobs[i]->slider.setBounds(x);}
 }
private:
 LookAndFeel_V4 skin;
 void timerCallback()override{status.setText("BPM "+String(p.tempo.load(),1)+"   |   IN "+String(Decibels::gainToDecibels(p.inPeak.load(),-90.f),1)+" dB   |   OUT "+String(Decibels::gainToDecibels(p.outPeak.load(),-90.f),1)+" dB   |   GR "+String(p.reduction.load()*100,0)+"%   |   "+(p.sideAvailable.load()?"Sidechain "+String(Decibels::gainToDecibels(p.sidePeak.load(),-90.f),1)+" dB":"No external sidechain enabled"),dontSendNotification);}
};
AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}
