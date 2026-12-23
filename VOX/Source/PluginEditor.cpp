#include "PluginEditor.h"
namespace {
const auto graphite=juce::Colour::fromRGB(22,25,33),panel=juce::Colour::fromRGB(30,34,44),cyan=juce::Colour::fromRGB(37,225,209),violet=juce::Colour::fromRGB(151,103,248),muted=juce::Colour::fromRGB(160,172,184);
}
VoxEditor::Style::Style(){
 setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
 setColour(juce::Slider::textBoxBackgroundColourId,graphite);
 setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
 setColour(juce::TextButton::buttonColourId,panel);
 setColour(juce::TextButton::buttonOnColourId,cyan.withAlpha(.25f));
 setColour(juce::TextButton::textColourOffId,juce::Colours::white);
 setColour(juce::TextButton::textColourOnId,cyan);
 setColour(juce::ComboBox::backgroundColourId,panel);
 setColour(juce::ComboBox::outlineColourId,muted.withAlpha(.3f));
 setColour(juce::ToggleButton::tickColourId,cyan);
}
void VoxEditor::Style::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&){
 auto bounds=juce::Rectangle<float>(float(x),float(y),float(w),float(h)).reduced(10);
 const float r=juce::jmax(4.f,juce::jmin(bounds.getWidth(),bounds.getHeight())*.5f),cx=bounds.getCentreX(),cy=bounds.getCentreY();
 juce::Path arc;arc.addCentredArc(cx,cy,r,r,0,start,end,true);g.setColour(juce::Colour::fromRGB(60,66,79));g.strokePath(arc,juce::PathStrokeType(4));
 juce::Path val;val.addCentredArc(cx,cy,r,r,0,start+(end-start)*0.0001f,start+(end-start)*juce::jmax(.0002f,pos),true);g.setColour(cyan);g.strokePath(val,juce::PathStrokeType(4));
 auto k=juce::Rectangle<float>(cx-r*.76f,cy-r*.76f,r*1.52f,r*1.52f);
 g.setGradientFill(juce::ColourGradient(juce::Colour::fromRGB(72,79,91),k.getX(),k.getY(),juce::Colour::fromRGB(20,23,30),k.getRight(),k.getBottom(),false));g.fillEllipse(k);
 g.setColour(juce::Colours::white.withAlpha(.15f));g.drawEllipse(k,1);
 const float a=start+pos*(end-start);
 g.setColour(cyan);g.drawLine(cx+std::sin(a)*r*.35f,cy-std::cos(a)*r*.35f,cx+std::sin(a)*r*.65f,cy-std::cos(a)*r*.65f,2);
}
VoxEditor::Control::Control(VoxProcessor& p,size_t i){
 const auto& d=vox::defs[i];isSwitch=d.isSwitch;
 label.setText(d.name,juce::dontSendNotification);label.setJustificationType(juce::Justification::centred);label.setColour(juce::Label::textColourId,muted);addAndMakeVisible(label);
 if(isSwitch){toggle.setButtonText("Enabled");addAndMakeVisible(toggle);toggleAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state,d.id,toggle);}
 else{
  slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,22);slider.setTextValueSuffix(d.unit);addAndMakeVisible(slider);
  sliderAttach=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state,d.id,slider);
 }
 lock.setButtonText("Lock");lock.setToggleState(p.locks[i],juce::dontSendNotification);lock.onClick=[&p,i,this]{p.locks[i]=lock.getToggleState();};addAndMakeVisible(lock);
}
void VoxEditor::Control::paint(juce::Graphics& g){g.setColour(panel);g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(3),9);}
void VoxEditor::Control::resized(){
 auto r=getLocalBounds().reduced(7);label.setBounds(r.removeFromTop(24));lock.setBounds(r.removeFromBottom(21).withSizeKeepingCentre(65,21));
 if(isSwitch)toggle.setBounds(r.withSizeKeepingCentre(87,26));else slider.setBounds(r);
}
VoxEditor::VoxEditor(VoxProcessor& p):AudioProcessorEditor(p),processor(p){
 setLookAndFeel(&style);setResizable(true,true);setResizeLimits(850,600,1700,1100);
 for(size_t i=0;i<vox::presets.size();++i)presetBox.addItem(vox::presets[i].name,int(i)+1);
 presetBox.setSelectedId(p.selectedPreset+1,juce::dontSendNotification);presetBox.onChange=[this]{processor.loadPreset(size_t(presetBox.getSelectedId()-1));};
 presetLabel.setText("PRESET / STYLE",juce::dontSendNotification);presetLabel.setColour(juce::Label::textColourId,muted);
 addAndMakeVisible(presetLabel);addAndMakeVisible(presetBox);addAndMakeVisible(autoButton);addAndMakeVisible(ab);addAndMakeVisible(undo);addAndMakeVisible(redo);addAndMakeVisible(original);addAndMakeVisible(status);
 autoButton.setColour(juce::TextButton::buttonColourId,violet.darker(.3f));
 autoButton.onClick=[this]{auto& a=processor.engine.analysis;if(a.state.load()==1||a.state.load()==2)a.cancel();else a.start();};
 ab.onClick=[this]{processor.compareAB();};undo.onClick=[this]{processor.undo();};redo.onClick=[this]{processor.redo();};
 originalAttach=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state,vox::defs[vox::Bypass].id,original);
 status.setColour(juce::Label::textColourId,muted);status.setText("Play vocal, then press AUTO MIX.",juce::dontSendNotification);
 for(int i=0;i<vox::GroupCount;++i){
  auto& button=groupButtons[size_t(i)];button=std::make_unique<juce::TextButton>(vox::groupNames[i]);button->setClickingTogglesState(false);button->onClick=[this,i]{chooseGroup(i);};addAndMakeVisible(*button);
 }
 for(size_t i=0;i<controls.size();++i){controls[i]=std::make_unique<Control>(p,i);addChildComponent(*controls[i]);}
 chooseGroup(group);setSize(1280,820);startTimerHz(30);
}
VoxEditor::~VoxEditor(){stopTimer();setLookAndFeel(nullptr);}
void VoxEditor::chooseGroup(int g){
 group=g;for(int i=0;i<vox::GroupCount;++i)groupButtons[size_t(i)]->setToggleState(i==g,juce::dontSendNotification);
 for(size_t i=0;i<controls.size();++i)controls[i]->setVisible(vox::defs[i].group==g);
 resized();repaint();
}
void VoxEditor::resized(){
 if(!groupButtons.back()||!controls.back())return;
 auto r=getLocalBounds().reduced(20);auto header=r.removeFromTop(74);header.removeFromLeft(juce::jmin(260,header.getWidth()/4));
 auto pr=header.removeFromLeft(juce::jmin(260,header.getWidth()/3));presetLabel.setBounds(pr.removeFromTop(18));presetBox.setBounds(pr.removeFromTop(36).reduced(1));header.removeFromLeft(9);
 autoButton.setBounds(header.removeFromLeft(135).removeFromTop(48));header.removeFromLeft(8);
 ab.setBounds(header.removeFromLeft(57).removeFromTop(38));undo.setBounds(header.removeFromLeft(55).removeFromTop(38));redo.setBounds(header.removeFromLeft(55).removeFromTop(38));original.setBounds(header.removeFromLeft(90).removeFromTop(38));
 status.setBounds(r.removeFromTop(34));r.removeFromTop(8);
 auto firstRow=r.removeFromTop(36);auto secondRow=r.removeFromTop(36);
 for(int i=0;i<vox::GroupCount;++i){auto& row=i<7?firstRow:secondRow;int remaining=i<7?7-i:vox::GroupCount-i;groupButtons[size_t(i)]->setBounds(row.removeFromLeft(row.getWidth()/remaining).reduced(3));}
 r.removeFromTop(12);meterRect=r.removeFromRight(126);r.removeFromRight(10);
 visual=r.removeFromTop(juce::jmax(110,r.getHeight()/3));r.removeFromTop(10);controlsRect=r;
 int count=0;for(size_t i=0;i<controls.size();++i)if(controls[i]->isVisible())++count;
 if(count==0)return;
 const int cols=std::min(count,juce::jmax(4,controlsRect.getWidth()/120));const int rows=(count+cols-1)/cols;int k=0;
 for(size_t i=0;i<controls.size();++i)if(controls[i]->isVisible()){
  auto col=k%cols,row=k/cols;controls[i]->setBounds(controlsRect.getX()+col*controlsRect.getWidth()/cols,controlsRect.getY()+row*controlsRect.getHeight()/rows,controlsRect.getWidth()/cols,controlsRect.getHeight()/rows);++k;
 }
}
void VoxEditor::paintMeter(juce::Graphics& g,juce::Rectangle<int> r,float val,const juce::String& name){
 g.setColour(muted);g.setFont(12);g.drawText(name,r.removeFromTop(22),juce::Justification::centred);
 g.setColour(juce::Colours::black.withAlpha(.45f));g.fillRoundedRectangle(r.toFloat(),4);
 float d=vox::db(val);
 auto filled=r.removeFromBottom(int(r.getHeight()*vox::clamp((d+60)/60,0,1)));g.setGradientFill(juce::ColourGradient(cyan,float(filled.getX()),float(filled.getBottom()),violet,float(filled.getX()),float(filled.getY()),false));g.fillRoundedRectangle(filled.toFloat(),4);
}
void VoxEditor::paint(juce::Graphics& g){
 g.fillAll(graphite);
 g.setColour(cyan);g.setFont(juce::Font(juce::FontOptions(38.f,juce::Font::bold)));g.drawText("VOX",20,15,230,43,juce::Justification::centredLeft);
 g.setColour(muted);g.setFont(12.f);g.drawText("N E X U S  /  S T U D I O",23,55,230,20,juce::Justification::centredLeft);
 g.setColour(panel);g.fillRoundedRectangle(visual.toFloat(),10);g.fillRoundedRectangle(meterRect.toFloat(),10);
 auto graph=visual.reduced(15);auto title=graph.removeFromTop(23);
 g.setColour(juce::Colours::white);g.setFont(15);g.drawText(group==vox::Compressor?"DYNAMICS  /  TRANSFER CURVE + HISTORY":"VOCAL DYNAMICS  /  GAIN REDUCTION HISTORY",title,juce::Justification::centredLeft);
 auto v=processor.values();auto curve=graph.removeFromLeft(group==vox::Compressor?graph.getWidth()/3:0);
 if(!curve.isEmpty()){
  curve.reduce(10,4);g.setColour(muted.withAlpha(.2f));
  for(int i=1;i<4;i++){float x=curve.getX()+curve.getWidth()*i*.25f,y=curve.getY()+curve.getHeight()*i*.25f;g.drawVerticalLine(int(x),float(curve.getY()),float(curve.getBottom()));g.drawHorizontalLine(int(y),float(curve.getX()),float(curve.getRight()));}
  g.drawLine(float(curve.getX()),float(curve.getBottom()),float(curve.getRight()),float(curve.getY()));
  juce::Path path;for(int i=0;i<=100;++i){const float x=-60+60*i*.01f;float y=x+vox::compressionDb(x,v[vox::CompThreshold],v[vox::CompRatio],v[vox::CompKnee]);float px=curve.getX()+curve.getWidth()*i*.01f,py=curve.getBottom()-curve.getHeight()*vox::clamp((y+60)/60,0,1);if(i==0)path.startNewSubPath(px,py);else path.lineTo(px,py);}
  g.setColour(cyan);g.strokePath(path,juce::PathStrokeType(2.f));
 }
 graph.reduce(8,3);g.setColour(muted.withAlpha(.22f));
 for(int i=0;i<4;++i){int y=graph.getY()+graph.getHeight()*i/4;g.drawHorizontalLine(y,float(graph.getX()),float(graph.getRight()));}
 juce::Path historyPath;for(int i=0;i<int(history.size());++i){auto h=history[size_t((historyPos+i)%int(history.size()))];float x=graph.getX()+graph.getWidth()*float(i)/float(history.size()-1),y=graph.getY()+graph.getHeight()*vox::clamp(h/24.f,0,1);if(i==0)historyPath.startNewSubPath(x,y);else historyPath.lineTo(x,y);}
 g.setColour(violet);g.strokePath(historyPath,juce::PathStrokeType(2));
 auto mr=meterRect.reduced(12);g.setColour(muted);g.setFont(12);g.drawText("LEVEL",mr.removeFromTop(20),juce::Justification::centred);auto main=mr.removeFromTop(juce::jmax(60,mr.getHeight()-100));paintMeter(g,main.removeFromLeft(main.getWidth()/2).reduced(6,0),in,"IN");paintMeter(g,main.reduced(6,0),out,"OUT");mr.removeFromTop(12);
 g.setColour(cyan);g.drawText("GR "+juce::String(gr,1)+" dB",mr.removeFromTop(20),juce::Justification::centred);
 g.setColour(muted);g.drawText("DE "+juce::String(processor.engine.deReduction.load(),1),mr.removeFromTop(20),juce::Justification::centred);
 g.drawText("LIM "+juce::String(processor.engine.limitReduction.load(),1),mr.removeFromTop(20),juce::Justification::centred);
}
void VoxEditor::timerCallback(){
 auto& a=processor.engine.analysis;auto state=a.state.load();
 if(state==3){float rms=a.rms.load(),pk=a.peak.load();processor.autoMix();status.setText("AUTO MIX applied • RMS "+juce::String(rms,1)+" dBFS • Peak "+juce::String(pk,1)+" dBFS • manual settings updated",juce::dontSendNotification);}
 else if(state==1||state==2){float p=a.progress.load();status.setText("Listening to active vocal… "+juce::String(p*10,1)+" / 10 s  |  waiting during silence",juce::dontSendNotification);}
 autoButton.setButtonText(state==1||state==2?"CANCEL":"AUTO MIX");ab.setButtonText(processor.slotB?"B / A":"A / B");
 in=std::max(processor.engine.inputMeter.load(),in*.92f);out=std::max(processor.engine.outputMeter.load(),out*.92f);gr=processor.engine.gainReduction.load();
 history[size_t(historyPos)]=gr;historyPos=(historyPos+1)%int(history.size());repaint(visual);repaint(meterRect);
}
