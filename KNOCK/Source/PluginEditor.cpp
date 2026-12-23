#include "PluginEditor.h"
namespace {
const juce::Colour bg(0xff11131a),panel(0xff1a1e28),line(0xff303746),text(0xffe2e8f4),muted(0xff8996a9),aqua(0xff25e3d4),purple(0xffb38cff);
const char* knobIds[]={"threshold","ratio","attack","release","knee","makeup","input","output","mix","lookahead","hp","link","saturation"};
const char* knobNames[]={"THRESHOLD","RATIO","ATTACK","RELEASE","KNEE","MAKEUP","INPUT","OUTPUT","MIX","LOOKAHEAD","SIDECHAIN HP","STEREO LINK","SATURATION"};
const char* buttonIds[]={"rms","autoGain","autoRelease","external","bypass","original"};
const char* buttonNames[]={"RMS (off: peak)","AUTO GAIN","AUTO RELEASE","EXT SC","BYPASS","ORIGINAL"};
void heading(juce::Graphics& g,juce::String s,juce::Rectangle<int> r){g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(12.f,juce::Font::bold)));g.drawText(s,r,juce::Justification::centredLeft);}
}
void KnockEditor::DialLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&){
    const auto box=juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(8);
    const float r=juce::jmin(box.getWidth(),box.getHeight())*.5f;
    if(r<=2)return;
    const auto c=box.getCentre();const auto ring=juce::Rectangle<float>(r*2,r*2).withCentre(c);
    g.setColour(line);juce::Path arc;arc.addCentredArc(c.x,c.y,r,r,0,start,end,true);g.strokePath(arc,juce::PathStrokeType(4.f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    arc.clear();const auto angle=start+(end-start)*pos;arc.addCentredArc(c.x,c.y,r,r,0,start,angle,true);g.setColour(aqua);g.strokePath(arc,juce::PathStrokeType(4,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    const auto disc=ring.reduced(7);g.setGradientFill(juce::ColourGradient(juce::Colour(0xff414957),disc.getTopLeft(),juce::Colour(0xff181b24),disc.getBottomRight(),false));
    g.fillEllipse(disc);g.setColour(juce::Colour(0xff697486));g.drawEllipse(disc,1);
    const auto p1=c+juce::Point<float>(std::sin(angle),-std::cos(angle))*(r-20);
    const auto p2=c+juce::Point<float>(std::sin(angle),-std::cos(angle))*(r-10);
    g.setColour(text);g.drawLine({p1,p2},2.5f);
}
KnockEditor::KnockEditor(KnockProcessor& proc):AudioProcessorEditor(proc),graph(proc),p(proc){
    setLookAndFeel(&look);
    look.setColour(juce::Slider::textBoxTextColourId,text);
    look.setColour(juce::Slider::textBoxBackgroundColourId,panel);
    look.setColour(juce::Slider::textBoxOutlineColourId,line);
    look.setColour(juce::ComboBox::backgroundColourId,panel);
    look.setColour(juce::ComboBox::textColourId,text);
    look.setColour(juce::ComboBox::outlineColourId,line);
    look.setColour(juce::ToggleButton::textColourId,text);
    look.setColour(juce::ToggleButton::tickColourId,aqua);
    for(size_t i=0;i<knobs.size();++i){
        auto& k=knobs[i];k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);k.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,22);k.setRotaryParameters(3.75f,8.82f,true);addAndMakeVisible(k);
        labels[i].setText(knobNames[i],juce::dontSendNotification);labels[i].setJustificationType(juce::Justification::centred);labels[i].setFont(juce::Font(juce::FontOptions(11.f,juce::Font::bold)));labels[i].setColour(juce::Label::textColourId,muted);addAndMakeVisible(labels[i]);
        knobAttachments[i]=std::make_unique<SA>(p.state,knobIds[i],k);
    }
    for(size_t i=0;i<toggles.size();++i){toggles[i].setButtonText(buttonNames[i]);addAndMakeVisible(toggles[i]);buttonAttachments[i]=std::make_unique<BA>(p.state,buttonIds[i],toggles[i]);}
    mode.addItemList({"CLEAN","FET STYLE","OPTICAL STYLE","BUS"},1);
    modeAttachment=std::make_unique<CA>(p.state,"mode",mode);addAndMakeVisible(mode);
    preset.setTextWhenNothingSelected("Choose a factory preset");for(int i=0;i<p.getNumPrograms();++i)preset.addItem(p.getProgramName(i),i+1);
    preset.onChange=[this]{auto id=preset.getSelectedId();if(id>0)p.setCurrentProgram(id-1);};addAndMakeVisible(preset);
    abA=p.state.copyState();abB=abA.createCopy();
    compare.onClick=[this]{
        if(bActive){abB=p.state.copyState();p.state.replaceState(abA.createCopy());}
        else {abA=p.state.copyState();p.state.replaceState(abB.createCopy());}
        bActive=!bActive;compare.setButtonText(bActive?"B • compare":"A • compare");
    };
    store.onClick=[this]{auto snapshot=p.state.copyState();abA=snapshot.createCopy();abB=snapshot.createCopy();};
    compare.setButtonText("A • compare");addAndMakeVisible(compare);addAndMakeVisible(store);
    addAndMakeVisible(graph);setResizable(true,true);setResizeLimits(850,640,1500,1000);setSize(1080,730);startTimerHz(30);
}
KnockEditor::~KnockEditor(){stopTimer();setLookAndFeel(nullptr);}
void KnockEditor::timerCallback(){graph.update();repaint(0,0,getWidth(),68);}
void KnockEditor::paint(juce::Graphics& g){
    g.fillAll(bg);g.setColour(panel);g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(12).withTrimmedTop(58),12);
    g.setColour(aqua);g.setFont(juce::Font(juce::FontOptions(27.f,juce::Font::bold)));g.drawText("KNOCK",22,13,170,35,juce::Justification::centredLeft);
    g.setColour(text);g.setFont(juce::Font(juce::FontOptions(12.f,juce::Font::bold)));g.drawText("NEXUS STUDIO / DYNAMICS",22,47,225,18,juce::Justification::centredLeft);
    g.setColour(muted);g.setFont(juce::Font(juce::FontOptions(12.f)));g.drawText("LATENCY "+juce::String(p.getLatencySamples())+" samples",getWidth()-202,47,180,18,juce::Justification::centredRight);
    g.setColour(line);g.drawHorizontalLine(67,20,(float)getWidth()-20);
}
void KnockEditor::resized(){
    auto header=getLocalBounds().removeFromTop(68).reduced(12,10);header.removeFromLeft(240);
    const int gap=8;auto presetWidth=juce::jmax(140,header.getWidth()-370);
    preset.setBounds(header.removeFromLeft(presetWidth).removeFromTop(34));header.removeFromLeft(gap);
    mode.setBounds(header.removeFromLeft(132).removeFromTop(34));header.removeFromLeft(gap);
    compare.setBounds(header.removeFromLeft(100).removeFromTop(34));header.removeFromLeft(gap);store.setBounds(header.removeFromTop(34));
    auto content=getLocalBounds().withTrimmedTop(78).reduced(25,12);
    graph.setBounds(content.removeFromTop((int)(content.getHeight()*.47f)));content.removeFromTop(14);
    auto switches=content.removeFromBottom(38);
    for(size_t i=0;i<toggles.size();++i)toggles[i].setBounds(switches.removeFromLeft(switches.getWidth()/(int)(toggles.size()-i)).reduced(2));
    auto upper=content.removeFromTop(content.getHeight()/2);
    for(size_t i=0;i<knobs.size();++i){
        auto& row=i<7?upper:content;const int remain=i<7?7-(int)i:13-(int)i;
        auto cell=row.removeFromLeft(row.getWidth()/remain).reduced(3);labels[i].setBounds(cell.removeFromTop(17));knobs[i].setBounds(cell);
    }
}
void KnockEditor::Graph::update(){
    auto peak=[&](float v,float old){return juce::jmax(juce::jlimit(-60.f,6.f,v),old-1.6f);};
    in=peak(p.inputMeter.load(),in);out=peak(p.outputMeter.load(),out);
    gr=juce::jlimit(0.f,60.f,p.gainReduction.load());history[write]=gr;write=(write+1)%history.size();repaint();
}
void KnockEditor::Graph::paint(juce::Graphics& g){
    auto r=getLocalBounds().reduced(5);g.setColour(bg);g.fillRoundedRectangle(r.toFloat(),8);r.reduce(12,12);
    auto meters=r.removeFromRight(160);auto transfer=r.removeFromLeft((int)(r.getWidth()*.48f));r.removeFromLeft(15);r.removeFromRight(12);
    heading(g,"TRANSFER / dB",transfer.removeFromTop(20));heading(g,"GAIN REDUCTION / HISTORY",r.removeFromTop(20));
    heading(g,"LEVELS",meters.removeFromTop(20));auto plot=transfer.reduced(10,8).toFloat();
    auto hist=r.reduced(5,8).toFloat();
    g.setColour(line);g.drawRect(plot,1);g.drawRect(hist,1);
    auto xp=[&](float v){return plot.getX()+(v+60)/60*plot.getWidth();};
    auto yp=[&](float v){return plot.getBottom()-(v+60)/60*plot.getHeight();};
    for(float level=-60;level<=0;level+=12){g.setColour(line);g.drawLine(xp(level),plot.getY(),xp(level),plot.getBottom());g.drawLine(plot.getX(),yp(level),plot.getRight(),yp(level));g.setColour(muted);g.setFont(10.f);g.drawText(juce::String((int)level),juce::Rectangle<float>(xp(level)-10,plot.getBottom()-12,24,12),juce::Justification::centred);}
    const auto s=p.settings();g.setColour(purple.withAlpha(.6f));g.drawLine(xp(s.threshold),plot.getY(),xp(s.threshold),plot.getBottom(),2);
    juce::Path unity;unity.startNewSubPath(plot.getBottomLeft());unity.lineTo(plot.getTopRight());g.setColour(muted.withAlpha(.5f));g.strokePath(unity,juce::PathStrokeType(1.f));
    juce::Path curve;for(int i=0;i<=120;++i){const float l=-60+i*.5f;const auto y=yp(l-knock::reduction(l,s.threshold,s.ratio,knock::Dynamics::modeKnee(s)));if(i==0)curve.startNewSubPath(xp(l),y);else curve.lineTo(xp(l),y);}
    g.setColour(aqua);g.strokePath(curve,juce::PathStrokeType(2.5f));
    for(int db=0;db<=24;db+=6){auto y=hist.getY()+db*hist.getHeight()/24;g.setColour(line);g.drawLine(hist.getX(),y,hist.getRight(),y);}
    juce::Path trace;for(size_t i=0;i<history.size();++i){auto x=hist.getX()+(float)i/(history.size()-1)*hist.getWidth();auto y=hist.getY()+juce::jmin(24.f,history[(write+i)%history.size()])*hist.getHeight()/24;if(i==0)trace.startNewSubPath(x,y);else trace.lineTo(x,y);}
    g.setColour(purple);g.strokePath(trace,juce::PathStrokeType(2.4f));g.setFont(12.f);g.drawText(juce::String(-gr,1)+" dB",juce::Rectangle<float>(hist.getRight()-70,hist.getY()+4,64,16),juce::Justification::centredRight);
    const std::array<float,3> levels{{in,out,-gr}};
    const char* names[]={"IN","OUT","GR"};
    for(int i=0;i<3;++i){auto m=meters.removeFromLeft(meters.getWidth()/(3-i)).reduced(6,0).toFloat();auto label=m.removeFromBottom(20);g.setColour(muted);g.setFont(12.f);g.drawText(names[i],label,juce::Justification::centred);auto val=m.removeFromTop(20);g.setColour(text);g.drawText(juce::String(levels[(size_t)i],1),val,juce::Justification::centred);auto track=m.reduced(6,2);g.setColour(panel);g.fillRoundedRectangle(track,3);float frac=i==2?juce::jlimit(0.f,1.f,gr/24.f):juce::jlimit(0.f,1.f,(levels[(size_t)i]+60)/66.f);auto bar=i==2?track.removeFromTop(track.getHeight()*frac):track.removeFromBottom(track.getHeight()*frac);g.setColour(i==2?purple:(levels[(size_t)i]>0?juce::Colour(0xffff836d):aqua));g.fillRoundedRectangle(bar,3);}
}
