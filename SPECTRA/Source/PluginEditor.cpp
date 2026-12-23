#include "PluginEditor.h"
using namespace juce;
using namespace spectra;
namespace {
const Colour bg(0xff11141a), panel(0xff1a202a), muted(0xff94a0b5), teal(0xff42e8ce), violet(0xffa288ff), bright(0xffedf5f9);
constexpr const char* keys[]={"freq","gain","q","threshold","range","attack","release"};
constexpr const char* names[]={"FREQUENCY","GAIN","Q","THRESHOLD","DYN RANGE","ATTACK","RELEASE"};
}
void SpectraEditor::Skin::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider&){
    const auto area=Rectangle<float>(float(x),float(y),float(w),float(h)).reduced(6);
    auto c=area.getCentre();float r=jmin(area.getWidth(),area.getHeight())*0.42f;
    Path track;track.addCentredArc(c.x,c.y,r,r,0,start,end,true);g.setColour(Colour(0xff333d4b));g.strokePath(track,PathStrokeType(3.0f));
    Path active;active.addCentredArc(c.x,c.y,r,r,0,start,start+pos*(end-start),true);g.setColour(teal);g.strokePath(active,PathStrokeType(3.0f));
    auto dial=Rectangle<float>(r*1.63f,r*1.63f).withCentre(c);
    g.setGradientFill(ColourGradient(Colour(0xff404956),dial.getX(),dial.getY(),Colour(0xff161b23),dial.getRight(),dial.getBottom(),false));g.fillEllipse(dial);
    g.setColour(Colour(0xff080c13));g.drawEllipse(dial,1.3f);
    const auto a=start+pos*(end-start);g.setColour(bright);g.drawLine(c.x+std::sin(a)*r*.35f,c.y-std::cos(a)*r*.35f,c.x+std::sin(a)*r*.68f,c.y-std::cos(a)*r*.68f,2.f);
}
SpectraEditor::SpectraEditor(SpectraProcessor& p):AudioProcessorEditor(&p),processor(p){
    skin.setColour(ComboBox::backgroundColourId, panel);skin.setColour(ComboBox::textColourId, bright);
    skin.setColour(ComboBox::outlineColourId, Colour(0xff394452));skin.setColour(PopupMenu::backgroundColourId,panel);
    skin.setColour(PopupMenu::textColourId,bright);skin.setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff35485e));
    skin.setColour(ToggleButton::textColourId,bright);skin.setColour(ToggleButton::tickColourId,teal);
    skin.setColour(TextButton::buttonColourId,panel);skin.setColour(TextButton::textColourOffId,bright);
    skin.setColour(Slider::textBoxTextColourId,bright);skin.setColour(Slider::textBoxBackgroundColourId,bg);
    skin.setColour(Slider::textBoxOutlineColourId,Colour(0xff293441));setLookAndFeel(&skin);
    addAndMakeVisible(graph);for(auto* c:{static_cast<Component*>(&preset),static_cast<Component*>(&band),static_cast<Component*>(&type),
        static_cast<Component*>(&route),static_cast<Component*>(&slope),static_cast<Component*>(&enabled),static_cast<Component*>(&solo),
        static_cast<Component*>(&bypass),static_cast<Component*>(&autoGain),static_cast<Component*>(&suggest),static_cast<Component*>(&add),
        static_cast<Component*>(&remove),static_cast<Component*>(&ab),static_cast<Component*>(&undo),static_cast<Component*>(&redo),static_cast<Component*>(&output)}) addAndMakeVisible(c);
    preset.addItemList(SpectraProcessor::presets(),1);preset.setTextWhenNothingSelected("Choose preset");
    preset.onChange=[this]{processor.applyPreset(preset.getSelectedItemIndex());selectBand(0);};
    for(int i=1;i<=numBands;++i)band.addItem("Band "+String(i),i);
    band.onChange=[this]{selectBand(band.getSelectedId()-1);};
    type.addItemList({"Bell","Low Shelf","High Shelf","Low Cut","High Cut","Notch","Band Pass"},1);
    route.addItemList({"Stereo","Mid","Side","Left","Right"},1);slope.addItemList({"6 dB/oct","12 dB/oct","24 dB/oct","48 dB/oct","96 dB/oct"},1);
    add.onClick=[this]{for(int i=0;i<numBands;++i)if(!processor.readSettings(i).enabled){processor.set(i,"enabled",1);selectBand(i);break;}};
    remove.onClick=[this]{processor.set(selected,"enabled",0);processor.set(selected,"solo",0);};
    undo.onClick=[this]{processor.undo.undo();}; redo.onClick=[this]{processor.undo.redo();};
    alternate=processor.state.copyState();
    ab.onClick=[this]{auto previous=processor.state.copyState();processor.state.replaceState(alternate);alternate=previous;};
    output.setSliderStyle(Slider::LinearHorizontal);output.setTextBoxStyle(Slider::TextBoxRight,false,60,22);output.setTextValueSuffix(" dB");
    outputAttachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(processor.state,"output",output);
    bypassAttachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,"bypass",bypass);
    autoGainAttachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,"autoGain",autoGain);
    for(size_t i=0;i<knobs.size();++i){
      auto& k=knobs[i];k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);k.setTextBoxStyle(Slider::TextBoxBelow,false,78,22);k.setNumDecimalPlacesToDisplay(i==2?2:1);
      k.setTextValueSuffix(i==0?" Hz":i==2?"":i>=5?" ms":" dB");addAndMakeVisible(k);
      labels[i].setText(names[i],dontSendNotification);labels[i].setJustificationType(Justification::centred);
      labels[i].setColour(Label::textColourId,muted);labels[i].setFont(FontOptions(11.0f));addAndMakeVisible(labels[i]);
    }
    selectBand(0);setResizable(true,true);setResizeLimits(850,570,1500,1000);setSize(1100,680);startTimerHz(30);
}
SpectraEditor::~SpectraEditor(){stopTimer();setLookAndFeel(nullptr);}
void SpectraEditor::selectBand(int i){
    selected=jlimit(0,numBands-1,i);band.setSelectedId(selected+1,dontSendNotification);
    for(size_t k=0;k<knobs.size();++k){knobAttachments[k].reset();knobAttachments[k]=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(processor.state,SpectraProcessor::id(selected,keys[k]),knobs[k]);}
    enabledAttachment.reset();soloAttachment.reset();typeAttachment.reset();routeAttachment.reset();slopeAttachment.reset();
    enabledAttachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,SpectraProcessor::id(selected,"enabled"),enabled);
    soloAttachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,SpectraProcessor::id(selected,"solo"),solo);
    typeAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(processor.state,SpectraProcessor::id(selected,"type"),type);
    routeAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(processor.state,SpectraProcessor::id(selected,"route"),route);
    slopeAttachment=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(processor.state,SpectraProcessor::id(selected,"slope"),slope);
    graph.repaint();
}
void SpectraEditor::resized(){
    auto area=getLocalBounds().reduced(16);auto header=area.removeFromTop(58);
    auto top=header.removeFromRight(jmin(580,getWidth()-260));preset.setBounds(top.removeFromLeft(150).reduced(3,14));ab.setBounds(top.removeFromLeft(58).reduced(3,14));undo.setBounds(top.removeFromLeft(62).reduced(3,14));redo.setBounds(top.removeFromLeft(62).reduced(3,14));bypass.setBounds(top.removeFromLeft(90).reduced(3,11));autoGain.setBounds(top.reduced(3,11));
    auto bottom=area.removeFromBottom(166);auto select=area.removeFromBottom(42);auto footer=bottom.removeFromBottom(32);
    band.setBounds(select.removeFromLeft(100).reduced(2,5));add.setBounds(select.removeFromLeft(82).reduced(2,5));remove.setBounds(select.removeFromLeft(76).reduced(2,5));enabled.setBounds(select.removeFromLeft(85).reduced(2,3));solo.setBounds(select.removeFromLeft(68).reduced(2,3));
    type.setBounds(select.removeFromLeft(120).reduced(2,5));route.setBounds(select.removeFromLeft(92).reduced(2,5));slope.setBounds(select.removeFromLeft(90).reduced(2,5));suggest.setBounds(select.reduced(2,3));
    graph.setBounds(area.reduced(0,5));
    const auto knobW=bottom.getWidth()/int(knobs.size());for(size_t i=0;i<knobs.size();++i){auto rect=bottom.removeFromLeft(knobW);labels[i].setBounds(rect.removeFromTop(22));knobs[i].setBounds(rect.reduced(6,1));}
    output.setBounds(footer.removeFromRight(190).reduced(0,3));
}
void SpectraEditor::paint(Graphics& g){
    g.fillAll(bg);g.setColour(teal);g.setFont(FontOptions(13,Font::bold));g.drawText("NEXUS STUDIO",18,16,220,16,Justification::centredLeft);
    g.setColour(bright);g.setFont(FontOptions(30,Font::bold));g.drawText("SPECTRA",18,29,220,39,Justification::centredLeft);
    auto footer=getLocalBounds().reduced(16).removeFromBottom(32); auto meters=footer.removeFromLeft(jmin(480,getWidth()-240));
    for(auto item:{std::pair<const char*,float>{"IN",processor.inputPeak.load()},{"OUT",processor.outputPeak.load()}}){
       auto a=meters.removeFromLeft(meters.getWidth()/(item.first[0]=='I'?2:1)).reduced(5,6);
       g.setColour(muted);g.setFont(FontOptions(11));g.drawText(item.first,a.removeFromLeft(29),Justification::centredLeft);
       auto db=float(toDb(item.second));g.drawText(String(db,1)+" dB",a.removeFromRight(65),Justification::centredRight);
       auto bar=a.reduced(3,5).toFloat();g.setColour(panel);g.fillRoundedRectangle(bar,3);
       g.setColour(db>0?violet:teal);g.fillRoundedRectangle(bar.withWidth(bar.getWidth()*jlimit(0.f,1.f,(db+60.f)/66.f)),3);
    }
    g.setColour(muted);g.drawText("OUTPUT",getWidth()-274,getHeight()-46,70,30,Justification::centredRight);
}
void SpectraEditor::timerCallback(){graph.update();graph.repaint();repaint(0,getHeight()-54,getWidth(),54);}
Rectangle<float> SpectraEditor::Graph::plot() const { return getLocalBounds().toFloat().reduced(12).withTrimmedLeft(38).withTrimmedBottom(24); }
float SpectraEditor::Graph::xFor(double hz) const{auto p=plot();const auto max=std::min(30000.,owner.processor.sampleRate.load()*0.49);return p.getX()+p.getWidth()*float(std::log(std::clamp(hz,10.,max)/10)/std::log(max/10));}
float SpectraEditor::Graph::hzFor(float x) const{auto p=plot();const auto max=std::min(30000.,owner.processor.sampleRate.load()*0.49);return float(10*std::pow(max/10,jlimit(0.f,1.f,(x-p.getX())/p.getWidth())));}
float SpectraEditor::Graph::yFor(double db) const {auto p=plot();return p.getY()+p.getHeight()*float((30-db)/60);}
float SpectraEditor::Graph::dbFor(float y) const {auto p=plot();return jlimit(-30.f,30.f,30.f-60.f*(y-p.getY())/p.getHeight());}
int SpectraEditor::Graph::findNode(Point<float> p) const{
    auto& pro=owner.processor;float best=15;int found=-1;
    for(int i=0;i<numBands;++i){auto s=pro.readSettings(i);if(!s.enabled)continue;const auto d=p.getDistanceFrom({xFor(s.hz),yFor(s.gain)});if(d<best){best=d;found=i;}}
    return found;
}
void SpectraEditor::Graph::update(){
    if(!owner.processor.takeFrame(in,out))return;
    auto run=[this](const std::array<float,2048>& data,std::array<float,1024>& bins){
       fftData.fill(0);for(size_t i=0;i<data.size();++i) fftData[i]=data[i]*float(0.5-0.5*std::cos(2*pi*i/(data.size()-1)));
       fft.performFrequencyOnlyForwardTransform(fftData.data(),true);
       for(size_t i=0;i<bins.size();++i){const float d=float(toDb(fftData[i]/512.f));bins[i]=haveFrame?0.65f*bins[i]+0.35f*d:d;}
    };
    run(in,inDb);run(out,outDb);haveFrame=true;
}
void SpectraEditor::Graph::paint(Graphics& g){
    g.fillAll(panel);auto p=plot();auto& proc=owner.processor;const auto sr=proc.sampleRate.load();g.setFont(FontOptions(11.f));
    for(auto f:{10,20,50,100,200,500,1000,2000,5000,10000,20000,30000}){
       if(f>sr*.49)continue;float x=xFor(f);g.setColour(Colour(0xff2e3743));g.drawVerticalLine(int(x),p.getY(),p.getBottom());g.setColour(muted);
       String label=f>=1000?String(f/1000)+"k":String(f);g.drawText(label,int(x)-23,int(p.getBottom()+8),46,16,Justification::centred);
    }
    for(int db=-30;db<=30;db+=10){float y=yFor(db);g.setColour(db==0?Colour(0xff566575):Colour(0xff2e3743));g.drawHorizontalLine(int(y),p.getX(),p.getRight());g.setColour(muted);g.drawText(String(db),4,int(y)-8,41,16,Justification::centredRight);}
    Graphics::ScopedSaveState save(g);g.reduceClipRegion(p.toNearestInt());
    auto spectrum=[&](auto& bins,Colour colour){if(!haveFrame)return;Path path;for(int x=0;x<int(p.getWidth());++x){
      const auto hz=hzFor(p.getX()+x);auto bin=jlimit(1,1023,int(hz*2048/sr));auto y=p.getBottom()-p.getHeight()*jlimit(0.f,1.f,(bins[size_t(bin)]+90.f)/90.f);if(x==0)path.startNewSubPath(p.getX(),y);else path.lineTo(p.getX()+x,y);
    }g.setColour(colour);g.strokePath(path,PathStrokeType(1.f));};
    spectrum(inDb,violet.withAlpha(0.45f));spectrum(outDb,teal.withAlpha(0.45f));
    std::array<Settings,numBands> settings;bool soloFound=false;
    for(int i=0;i<numBands;++i){settings[size_t(i)]=proc.readSettings(i);if(settings[size_t(i)].enabled&&settings[size_t(i)].solo){if(soloFound)settings[size_t(i)].solo=false;else soloFound=true;}}
    Path curve;for(int x=0;x<int(p.getWidth());x+=3){double db=0;auto hz=hzFor(p.getX()+x);for(int i=0;i<numBands;++i){
       auto& s=settings[size_t(i)];if(soloFound&&!s.solo)continue;db+=response(s,hz,sr,proc.activity[size_t(i)].load());
    }auto y=yFor(jlimit(-50.,50.,db));if(x==0)curve.startNewSubPath(p.getX(),y);else curve.lineTo(p.getX()+x,y);}
    g.setColour(teal);g.strokePath(curve,PathStrokeType(2.f));
    for(int i=0;i<numBands;++i){auto& s=settings[size_t(i)];if(!s.enabled)continue;auto x=xFor(s.hz),y=yFor(s.gain);const auto colour=i==owner.selected?teal:violet;
       g.setColour(colour.withAlpha(.18f));g.fillEllipse(x-15,y-15,30,30);g.setColour(colour);g.fillEllipse(x-10,y-10,20,20);g.setColour(bg);g.drawText(String(i+1),int(x)-10,int(y)-10,20,20,Justification::centred);
    }
    if(owner.suggest.getToggleState()&&haveFrame){
       int best=0;float excess=7;for(int i=5;i<700;++i){float local=inDb[size_t(i)]-(inDb[size_t(i-4)]+inDb[size_t(i+4)])*.5f;if(local>excess&&inDb[size_t(i)]>-45){best=i;excess=local;}}
       if(best){float x=xFor(best*sr/2048);g.setColour(Colour(0xfff8bd73));g.drawVerticalLine(int(x),p.getY(),p.getBottom());g.drawText("Peak suggestion "+String(int(best*sr/2048))+" Hz",p.getX()+8,p.getY()+26,200,17,Justification::centredLeft);}
    }
    g.setColour(bright);g.drawText("EQ response (nominal)  ·  Input (violet)  ·  Output (turquoise)",p.getX()+8,p.getY()+5,p.getWidth()-16,18,Justification::centredLeft);
}
void SpectraEditor::Graph::mouseDown(const MouseEvent& e){int i=findNode(e.position);draggingBand=e.mods.isPopupMenu()?-1:i;if(i>=0){owner.selectBand(i);if(e.mods.isPopupMenu()){owner.processor.set(i,"enabled",0);owner.processor.set(i,"solo",0);}}}
void SpectraEditor::Graph::mouseDrag(const MouseEvent& e){
    int i=draggingBand;if(i<0||!owner.processor.readSettings(i).enabled||e.mods.isPopupMenu())return;owner.processor.set(i,"freq",hzFor(e.position.x));owner.processor.set(i,"gain",dbFor(e.position.y));repaint();
}
void SpectraEditor::Graph::mouseDoubleClick(const MouseEvent& e){
    if(findNode(e.position)>=0)return;
    for(int i=0;i<numBands;++i)if(!owner.processor.readSettings(i).enabled){owner.processor.set(i,"freq",hzFor(e.position.x));owner.processor.set(i,"gain",dbFor(e.position.y));owner.processor.set(i,"type",0);owner.processor.set(i,"enabled",1);owner.selectBand(i);return;}
}
void SpectraEditor::Graph::mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w){
    const int i=findNode(e.position);if(i>=0){owner.processor.set(i,"q",float(jlimit(0.1,40.0,owner.processor.readSettings(i).q*std::exp(double(w.deltaY)))));owner.selectBand(i);}
}
