#include "Dsp.h"
#include <iostream>
#include <cmath>
#include <cstdlib>
using namespace spectra;
void check(bool x,const char* msg){ if(!x){std::cerr<<msg<<"\n"; std::exit(1);} }
int main(){
  for(double sr : {44100.,48000.,96000.,192000.}){
    Settings s; s.enabled=true;s.hz=1000;s.gain=12;s.q=1;
    check(std::abs(response(s,1000,sr)-12)<0.001,"bell center gain");
    s.type=lowCut;s.hz=1000;s.slope=4;
    check(response(s,500,sr)<-90,"96dB low cut");
    s.type=highCut;check(response(s,2000,sr)<-90,"96dB high cut");
    s.type=notch;check(response(s,1000,sr)<-100,"notch");
    s.type=lowShelf;check(std::abs(response(s,20,sr)-12)<0.1,"low shelf");
    s.type=highShelf;check(std::abs(response(s,16000,sr)-12)<0.1,"high shelf");
    s.type=bell; s.route=left;s.gain=6; Band b; b.prepare(sr);b.update(s);
    for(int i=0;i<int(sr/10);i++){
      float x=std::sin(2*pi*1000*i/sr)*0.4f, l=x,r=x;b.process(l,r,false,false);
      check(std::isfinite(l)&&r==x,"L-only processing");
    }
    s.route=stereo;s.range=-12;s.threshold=-35;s.attack=1;s.release=100;b.update(s);
    for(int i=0;i<int(sr*0.4);i++){float l=std::sin(2*pi*1000*i/sr)*0.8f,r=l;b.process(l,r,false,false);check(std::isfinite(l),"finite dynamic band");}
    check(b.dynamicGain()<-8,"dynamic gain reacts to input");
    s.route=side;s.range=0; b.update(s);
    for(int i=0;i<1000;++i){float x=std::sin(2*pi*1000*i/sr)*0.4f, l=x,r=x;b.process(l,r,false,false);check(std::abs(l-x)<1e-6&&std::abs(r-x)<1e-6,"side-only ignores centered input");}
    s.route=mid;b.update(s);
    for(int i=0;i<1000;++i){float x=std::sin(2*pi*1000*i/sr)*0.4f, l=x,r=-x;b.process(l,r,false,false);check(std::abs(l-x)<1e-6&&std::abs(r+x)<1e-6,"mid-only ignores anti-phase input");}
    for(int type=0;type<7;++type){
      s.type=type;s.hz=30000;s.gain=30;s.q=40;s.slope=4;s.route=stereo;
      b.update(s);for(int i=0;i<3000;++i){float l=(i==0)?1.f:0.f,r=l;b.process(l,r,true,false);check(std::isfinite(l)&&std::abs(l)<10000,"extreme parameter impulse");}
    }
  }
  std::cout<<"DSP checks passed at 44.1/48/96/192 kHz\n";
}
