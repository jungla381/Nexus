#pragma once
#include "Parameters.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
namespace vox {
inline float db(float x){ return 20.f*std::log10(std::max(1e-8f,std::abs(x))); }
inline float gain(float x){ return std::pow(10.f,x*.05f); }
inline float clamp(float x,float a,float b){ return std::max(a,std::min(b,x)); }
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline float coef(float hz,float sr){ return 1.f-std::exp(-6.28318530718f*std::min(hz,sr*.45f)/sr); }
inline float smooth(float ms,float sr){return 1.f-std::exp(-1000.f/std::max(ms*sr,1.f));}
inline float compressionDb(float level,float threshold,float ratio,float knee) {
 const float d=level-threshold, slope=1.f/ratio-1.f;
 if(knee>.001f && std::abs(d)<knee*.5f) return slope*(d+knee*.5f)*(d+knee*.5f)/(2.f*knee);
 return slope*std::max(0.f,d);
}
struct Biquad {
 float b0=1,b1=0,b2=0,a1=0,a2=0;
 std::array<float,2> z1{},z2{};
 enum Type { Peak, Highpass, LowShelf, HighShelf };
 void set(Type type,float sr,float f,float q,float g){
  const float w=6.28318530718f*clamp(f,10,sr*.45f)/sr, c=std::cos(w), s=std::sin(w), a=s/(2*q), A=std::sqrt(gain(g)); float a0=1;
  if(type==Peak){ b0=1+a*A;b1=-2*c;b2=1-a*A;a0=1+a/A;a1=-2*c;a2=1-a/A; }
  else if(type==Highpass){b0=(1+c)*.5f;b1=-(1+c);b2=b0;a0=1+a;a1=-2*c;a2=1-a;}
  else {
   const float beta=std::sqrt(2.f*A)*s;
   if(type==LowShelf){
    b0=A*((A+1)-(A-1)*c+beta); b1=2*A*((A-1)-(A+1)*c); b2=A*((A+1)-(A-1)*c-beta);
    a0=(A+1)+(A-1)*c+beta; a1=-2*((A-1)+(A+1)*c); a2=(A+1)+(A-1)*c-beta;
   } else {
    b0=A*((A+1)+(A-1)*c+beta); b1=-2*A*((A-1)+(A+1)*c); b2=A*((A+1)+(A-1)*c-beta);
    a0=(A+1)-(A-1)*c+beta; a1=2*((A-1)-(A+1)*c); a2=(A+1)-(A-1)*c-beta;
   }
  }
  b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0;
 }
 float run(float x,int c){ float y=b0*x+z1[c]; z1[c]=b1*x-a1*y+z2[c]; z2[c]=b2*x-a2*y; return y; }
};
struct Ring {
 std::vector<float> data;
 size_t pos=0;
 void prepare(size_t n){data.assign(std::max(size_t(8),n),0);pos=0;}
 float read(float delay) const {
  if(data.empty())return 0;
  delay=clamp(delay,1.f,float(data.size()-2));
  size_t d=static_cast<size_t>(delay);float frac=delay-float(d);
  return lerp(data[(pos+data.size()-d)%data.size()],data[(pos+data.size()-d-1)%data.size()],frac);
 }
 void write(float x){ if(data.empty())return;data[pos]=x;if(++pos>=data.size())pos=0; }
};
struct Analysis {
 std::atomic<int> state{0}; // 0 idle, 1 request, 2 listening, 3 result
 std::atomic<float> progress{0}, rms{-30},peak{-30}, noise{-65}, low{0},mid{0}, high{0}, dynamic{0};
 float sr=44100, lp1=0,lp2=0,lp3=0, sq=0, mx=0, le=0, me=0, he=0, noiseSq=0, minFrame=0,maxFrame=0, fsq=0;
 int frame=0; long sampleCount=0, nNoise=0; 
 void prepare(float s){sr=s;state.store(0);progress.store(0);}
 void start(){state.store(1);}
 void cancel(){state.store(0);progress.store(0);}
 void process(float x) {
  const int st=state.load(std::memory_order_relaxed);
  if(st==1){
   lp1=lp2=lp3=sq=mx=le=me=he=noiseSq=fsq=env=0;minFrame=1.f;maxFrame=0;frame=0;sampleCount=nNoise=0;progress.store(0);
   int expected=1;state.compare_exchange_strong(expected,2);
  } else if(st!=2) return;
  lp1+=coef(250,sr)*(x-lp1);lp2+=coef(1200,sr)*(x-lp2);lp3+=coef(5500,sr)*(x-lp3);
  const float x2=x*x; fsq+=x2; frame++;
  if(frame>=int(sr*.02f)){
   float fr=std::sqrt(fsq/float(frame));
   if(fr>gain(-48)){ minFrame=std::min(minFrame,fr);maxFrame=std::max(maxFrame,fr); }
   else { noiseSq+=fsq;nNoise+=frame; }
   fsq=0;frame=0;
  }
  // Estimate active speech with a short running envelope, rather than count isolated peaks.
  env=std::max(std::abs(x),env*.9995f);
  if(env<gain(-48))return;
  sq+=x2;mx=std::max(mx,std::abs(x));le+=lp1*lp1; me+=(lp2-lp1)*(lp2-lp1);he+=(x-lp3)*(x-lp3);
  ++sampleCount;
  if(sampleCount%2048==0)progress.store(clamp(float(sampleCount)/(10*sr),0,1));
  if(sampleCount>=long(10*sr)){
   float total=std::max(sq,1e-9f);
   rms.store(db(std::sqrt(total/float(sampleCount))));peak.store(db(mx));noise.store(nNoise>0?db(std::sqrt(noiseSq/float(nNoise))):-65);
   low.store(le/total);mid.store(me/total);high.store(he/total);dynamic.store(clamp(db(maxFrame)-db(minFrame),0,50));
   progress.store(1);int expected=2;state.compare_exchange_strong(expected,3);
  }
 }
 float env=0;
};
class Engine {
public:
 float sr=44100; int channels=2;
 Analysis analysis;
 std::atomic<float> inputMeter{0},outputMeter{0},gainReduction{0},deReduction{0},limitReduction{0};
 void prepare(double rate,int n){
  sr=float(std::max(1000.,rate));channels=std::max(1,std::min(2,n)); 
  filters={}; gateEnv=noiseEnv=detEnv=deEnv=compEnv=parEnv=0;gateG=deG=compG=parG=limG=1;autoIn=autoOut=0;hold=0;
  lpSC={};lpDe={};lpSat={};lpEx={};lpDel={};lpRev={};wet={};first=true;
  for(auto& d:del)d.prepare(size_t(sr*1.6f)+8);
  for(auto& d:doub)d.prepare(size_t(sr*.07f)+8);
  for(auto& row:rev)for(auto& r:row)r.prepare(size_t(sr*.085f)+8);
  analysis.prepare(sr);
 }
 void process(float* const* data,int n,int count,const Values& p){
  if(!data||count<=0||n<=0)return;n=std::min(n,2);
  const bool initial=first;first=false;
  if(initial)for(size_t i=0;i<Count;++i)wet[i]=p[i];
  filters[0].set(Biquad::Highpass,sr,p[HPFreq],.707f,0); filters[1].set(Biquad::Peak,sr,p[MudFreq],p[MudQ],p[MudGain]);filters[2].set(Biquad::Peak,sr,p[BoxFreq],p[BoxQ],p[BoxGain]);filters[3].set(Biquad::Peak,sr,p[EdgeFreq],p[EdgeQ],p[EdgeGain]);
  filters[4].set(Biquad::LowShelf,sr,180,.707f,p[Body]);filters[5].set(Biquad::Peak,sr,3000,.9f,p[Presence]);filters[6].set(Biquad::HighShelf,sr,9000,.707f,p[Air]);
  const float inG=gain(p[Input]),outG=gain(p[Output]), gateA=smooth(p[GateAttack],sr),gateR=smooth(p[GateRelease],sr),deA=smooth(p[DeAttack],sr),deR=smooth(p[DeRelease],sr),
  compA=smooth(p[CompAttack]*(p[CompMode]==1?.5f:p[CompMode]==2?1.8f:1.f),sr),
  compR=smooth(p[CompRelease]*(p[CompMode]==2?1.7f:1.f),sr), limR=smooth(p[LimRelease],sr),
  meterS=smooth(5,sr),moduleS=smooth(8,sr), 
  scC=coef(p[CompSC],sr), deC=coef(p[DeFreq],sr), satC=coef(p[SatTone],sr),exC=coef(p[ExFreq],sr),delC=coef(p[DelCut],sr),
  revC=coef(15000*(1-p[RevDamp]*.009f),sr);
  const float noiseA=smooth(4,sr),noiseR=smooth(140,sr),pa=smooth(5,sr),pr=smooth(100,sr), gateMin=gain(-p[GateRange]),noiseMin=gain(-p[NoiseAmount]),noiseFloor=p[NoiseFloor],gateThresh=gain(p[GateThreshold]),compIn=gain(p[CompInput]),compOverall=gain(p[CompMakeup]+p[CompInput]+p[CompOutput]), satDrive=gain(p[SatDrive]),satNormal=std::max(1.f,std::sqrt(satDrive)),satOut=gain(p[SatOutput]),parMakeup=gain(clamp(-p[ParThreshold]*.3f,0.f,12.f)),limInput=gain(p[LimInput]),limCeil=gain(p[LimCeiling]);
  std::array<std::array<float,4>,2> revTm{},revFb{};
  constexpr float times[]{29.7f,37.1f,41.1f,43.7f};
  for(int c=0;c<n;++c)for(size_t k=0;k<4;++k){revTm[c][k]=times[k]*(.5f+p[RevSize]*.01f)+(c?2.1f:0);revFb[c][k]=std::pow(.001f,revTm[c][k]*.001f/std::max(.1f,p[RevDecay]));}
  constexpr Param toggles[]={Bypass,AutoGain,NoiseOn,GateOn,EqOn,DeOn,CompOn,SatOn,ToneOn,ParOn,ExOn,DoubOn,RevOn,DelOn,LimOn};
  float inPeak=0,outPeak=0, cGR=0,dGR=0,lGR=0;
  for(int s=0;s<count;++s){
   float x[2]{},dry[2]{},det=0; 
   for(int c=0;c<n;++c){float a=data[c][s];if(!std::isfinite(a))a=0;dry[c]=a;x[c]=a*inG;inPeak=std::max(inPeak,std::abs(dry[c]));det=std::max(det,std::abs(x[c]));}
   if(analysis.state.load(std::memory_order_relaxed)!=0)analysis.process(n==1?dry[0]:(dry[0]+dry[1])*.5f);
   for(auto t:toggles)wet[t]+=moduleS*(p[t]-wet[t]);
   noiseEnv=lerp(noiseEnv,det,(det>noiseEnv?noiseA:noiseR));
   const float noiseAtt=clamp((db(noiseEnv)-noiseFloor)/12.f,0.f,1.f);
   float ng=lerp(noiseMin,1.f,noiseAtt);
   gateEnv+= (det>gateEnv?gateA:gateR)*(det-gateEnv);
   if(gateEnv>gateThresh)hold=int(sr*p[GateHold]*.001f);
   bool open=hold>0 || gateEnv>gateThresh; if(hold>0)--hold;
   const float gateTarget=open?1.f:gateMin;gateG+=(open?gateA:gateR)*(gateTarget-gateG);
   float deDet=0,scDet=0;
   for(int c=0;c<n;++c){
    x[c]*=lerp(1,ng,wet[NoiseOn])*lerp(1,gateG,wet[GateOn]);
    float eq=x[c];for(int i=0;i<4;++i)eq=filters[i].run(eq,c);x[c]=lerp(x[c],eq,wet[EqOn]);
    lpDe[c]+=deC*(x[c]-lpDe[c]);deDet=std::max(deDet,std::abs(x[c]-lpDe[c]));
   }
   deEnv+=(deDet>deEnv?deA:deR)*(deDet-deEnv);
   const float deTarget=gain(-clamp((db(deEnv)-p[DeThreshold])*.8f,0.f,p[DeRange]));
   deG+=(deTarget<deG?deA:deR)*(deTarget-deG);dGR=std::max(dGR,-db(deG)*wet[DeOn]);
   for(int c=0;c<n;++c){
    x[c]+=(x[c]-lpDe[c])*(deG-1.f)*wet[DeOn]*p[DeMix]*.01f;
    lpSC[c]+=scC*(x[c]-lpSC[c]);scDet=std::max(scDet,std::abs(x[c]-lpSC[c])*compIn);
   }
   compEnv+=(scDet>compEnv?compA:compR)*(scDet-compEnv);
   float target=gain(compressionDb(db(compEnv),p[CompThreshold],p[CompRatio],p[CompKnee]));
   compG+=(target<compG?compA:compR)*(target-compG);cGR=std::max(cGR,-db(compG)*wet[CompOn]);
   for(int c=0;c<n;++c){
    const float controlled=x[c]*compG*compOverall;
    x[c]=lerp(x[c],controlled,wet[CompOn]*p[CompMix]*.01f);
    const float z=x[c]*satDrive;
    float shaped=0;switch(int(p[SatMode])){
     case 1:shaped=std::tanh(z+.12f*z*z)-.08f*std::tanh(z*z);break;
     case 2:shaped=z/(1.f+std::abs(z));break;
     case 3:shaped=clamp(z,-1.f,1.f);break;
     case 4:shaped=std::atan(z*2.f)*.63661977f;break;
     default:shaped=std::tanh(z);break;
    }
    shaped/=satNormal;lpSat[c]+=satC*(shaped-lpSat[c]);
    x[c]=lerp(x[c],lpSat[c]*satOut,wet[SatOn]*p[SatMix]*.01f);
    float eq=x[c];for(int f=4;f<7;++f)eq=filters[f].run(eq,c);x[c]=lerp(x[c],eq,wet[ToneOn]);
   }
   float pd=0;for(int c=0;c<n;++c) pd=std::max(pd,std::abs(x[c]));
   parEnv+=(pd>parEnv?pa:pr)*(pd-parEnv);parG+=pa*(gain(compressionDb(db(parEnv),p[ParThreshold],p[ParRatio],8))-parG);
   for(int c=0;c<n;++c){
    x[c]=lerp(x[c],x[c]*parG*parMakeup,wet[ParOn]*p[ParMix]*.01f);
    lpEx[c]+=exC*(x[c]-lpEx[c]);float h=x[c]-lpEx[c];float harmonic=std::tanh(h*(1+p[ExAmount]*.035f))-h;
    x[c]+=harmonic*wet[ExOn]*p[ExMix]*.01f;
   }
   if(n==2){
    float dd[2];for(int c=0;c<2;++c){dd[c]=doub[c].read(sr*.001f*p[DoubTime]*(c?1.47f:1.f));doub[c].write(x[c]);}
    const float side=(dd[0]-dd[1])*.5f*p[DoubWidth]*.01f;
    x[0]+=side*p[DoubMix]*.01f*wet[DoubOn];x[1]-=side*p[DoubMix]*.01f*wet[DoubOn];
   }
   for(int c=0;c<n;++c){
    float acc=0;
    for(size_t k=0;k<4;++k){
     float tm=revTm[c][k],tap=rev[c][k].read(tm*.001f*sr);
     float fb=revFb[c][k];lpRev[c][k]+=revC*(tap-lpRev[c][k]);
     rev[c][k].write(clamp(x[c]*wet[RevOn]+lpRev[c][k]*fb,-4.f,4.f));acc+=tap;
    }
    x[c]=lerp(x[c],x[c]+acc*.3f,wet[RevOn]*p[RevMix]*.01f);
   }
   float dd[2]{};for(int c=0;c<n;++c){dd[c]=del[c].read(p[DelTime]*.001f*sr);lpDel[c]+=delC*(dd[c]-lpDel[c]);}
   for(int c=0;c<n;++c){
    const int fb=(p[DelPing]>.5f&&n==2)?1-c:c;
    del[c].write(clamp(x[c]*wet[DelOn]+lpDel[fb]*p[DelFeedback]*.01f,-4.f,4.f));
    x[c]+=lpDel[c]*wet[DelOn]*p[DelMix]*.01f;
   }
   float peak=0;for(int c=0;c<n;++c)peak=std::max(peak,std::abs(x[c]*limInput));
   float wanted=peak>limCeil?limCeil/peak:1.f;
   limG=wanted<limG?wanted:limG+limR*(wanted-limG);lGR=std::max(lGR,-db(limG)*wet[LimOn]);
   for(int c=0;c<n;++c){
    x[c]=lerp(x[c],x[c]*limInput*limG,wet[LimOn]);
    autoIn+=meterS*(dry[c]*dry[c]-autoIn);autoOut+=meterS*(x[c]*x[c]-autoOut);
    const float compensate=clamp(std::sqrt((autoIn+1e-6f)/(autoOut+1e-6f)),.5f,2.f);
    float y=lerp(dry[c],x[c]*lerp(1.f,compensate,wet[AutoGain])*outG,p[Mix]*.01f);
    // Keep sample peaks below ceiling after makeup/compensation, but let bypass remain bit-transparent.
    if(wet[LimOn]>.001f){const float ceiling=limCeil;y=lerp(y,clamp(y,-ceiling,ceiling),wet[LimOn]);}
    y=wet[Bypass]>=.999999f?dry[c]:lerp(y,dry[c],wet[Bypass]);if(!std::isfinite(y))y=0;data[c][s]=y;outPeak=std::max(outPeak,std::abs(y));
   }
  }
  inputMeter.store(inPeak);outputMeter.store(outPeak);gainReduction.store(cGR);deReduction.store(dGR);limitReduction.store(lGR);
 }
private:
 std::array<Biquad,7> filters{};
 std::array<Ring,2> del,doub;
 std::array<std::array<Ring,4>,2> rev;
 std::array<float,2> lpSC{},lpDe{},lpSat{},lpEx{},lpDel{};
 std::array<std::array<float,4>,2> lpRev{};
 Values wet{};
 float gateEnv=0,noiseEnv=0,detEnv=0,deEnv=0,compEnv=0,parEnv=0;
 float gateG=1,deG=1,compG=1,parG=1,limG=1,autoIn=0,autoOut=0;
 int hold=0;bool first=true;
};
}
