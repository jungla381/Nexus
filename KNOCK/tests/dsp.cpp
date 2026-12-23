#include "Dynamics.h"
#include "PresetManager.h"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace knock;
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
void step(Dynamics& d, Settings s, float sig, float sc, int n, int ch=2,bool ext=false){
    for(int i=0;i<n;++i){auto y=d.process({sig,sig},{sc,sc},ch,ext,s);check(std::isfinite(y[0]),"nonfinite output");if(ch==2)check(std::isfinite(y[1]),"nonfinite stereo");}
}
int main(){
    check(std::abs(reduction(-6,-18,4,0)-9)<.001f,"curve ratio");check(reduction(-20,-18,4,0)==0,"hard knee below");
    check(std::abs(reduction(-18,-18,4,8)-.75f)<.001f,"soft knee center");
    check(std::abs(reduction(-6,-18,21,0)-12)<.001f,"limiting ratio");
    for(double rate:{44100.,48000.,96000.,192000.}){
        Dynamics d;d.prepare(rate);Settings s;s.detectorHP=0;s.threshold=-24;s.ratio=4;s.attack=10;s.release=100;s.knee=0;
        step(d,s,1,0,(int)rate);check(std::abs(d.gainReduction()-18)<.05f,"steady reduction");
        step(d,s,0,0,(int)rate);check(d.gainReduction()<.02f,"release");
        d.reset();step(d,s,.01f,1,(int)rate,1,true);check(d.gainReduction()>17.9f,"external sidechain");d.reset();
        step(d,s,.01f,1,(int)rate,2,false);check(d.gainReduction()<.01f,"internal sidechain ignores external input");
        d.reset();s.ratio=1;s.autoGain=false;s.mode=0;s.saturation=0;
        auto y=d.process({.5f,.5f},{0,0},2,false,s);check(std::abs(y[0])<1e-8,"latency before impulse");
        for(int j=1;j<=d.getLatency();++j){y=d.process({0,0},{0,0},2,false,s);if(j<d.getLatency())check(std::abs(y[0])<1e-8,"latency leak");}
        check(std::abs(y[0]-.5f)<.001f,"reported latency impulse");
        d.reset();s.ratio=4;s.attack=100;step(d,s,1,0,d.getLatency()+(int)(rate*.05));float slow=d.gainReduction();
        d.reset();s.attack=.05f;step(d,s,1,0,d.getLatency()+(int)(rate*.05));check(d.gainReduction()>slow+5,"attack timing");
        for(auto p:presets()){d.reset();step(d,p.s,.7f,0,(int)(rate*.08),1);step(d,p.s,.1f,.8f,(int)(rate*.08),2,true);}
    }
    std::cout<<"KNOCK: curve, impulse latency, attack/release, sidechain, 25 presets, mono/stereo and four sample rates passed.\n";
}
