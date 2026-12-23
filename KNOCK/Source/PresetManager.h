#pragma once
#include "Dynamics.h"
namespace knock {
struct Preset { const char* name; Settings s; };
inline Settings preset(float t,float ra,float a,float r,float k,float m,int mode,float mix=100,bool rms=false,float hp=80,float sat=0,float ahead=0) {
    Settings s; s.threshold=t;s.ratio=ra;s.attack=a;s.release=r;s.knee=k;s.makeup=m;s.mode=mode;s.mix=mix;s.rms=rms;s.detectorHP=hp;s.saturation=sat;s.lookahead=ahead;return s;
}
inline const std::array<Preset,25>& presets() {
    static const std::array<Preset,25> items {{
        {"Modern Rap Lead",preset(-22,4,8,90,4,4,1,100,false,100,7)},
        {"Trap Vocal",preset(-25,5,5,82,5,6,1,100,false,110,12)},
        {"Drill Vocal",preset(-24,6,3,70,3,5,1,95,false,120,14)},
        {"Reggaeton Lead",preset(-20,4,12,105,6,4,0,100,true,90,4)},
        {"Smooth R&B",preset(-25,2.7f,25,200,12,4,2,100,true,75)},
        {"Aggressive Vocal",preset(-28,8,1,55,2,6,1,90,false,100,20)},
        {"Transparent Vocal",preset(-17,2,15,140,10,2,0,100,true,85)},
        {"Natural Vocal",preset(-19,2.4f,25,160,8,3,2,100,true,80)},
        {"Vocal Leveler",preset(-29,3,30,300,15,6,2,100,true,75)},
        {"Parallel Vocal",preset(-28,8,5,95,5,7,1,45,false,90)},
        {"Backing Vocals",preset(-25,4,10,140,10,4,0,100,true,130)},
        {"Pop Vocal",preset(-22,3.8f,10,120,7,4,0,100,true,95)},
        {"Rock Vocal",preset(-25,6,4,80,5,5,1,100,false,90,15)},
        {"Punchy Drums",preset(-18,5,25,70,3,3,1,85,false,45,7)},
        {"Drum Bus",preset(-16,3,30,110,6,2,3,90,false,65)},
        {"Kick Control",preset(-16,4,12,75,3,3,0,100,false,0)},
        {"Snare Punch",preset(-20,5,18,65,3,4,1,100,false,55,12)},
        {"808 Control",preset(-13,3,20,140,6,2,0,100,true,0)},
        {"Bass Guitar",preset(-22,4,15,120,7,4,2,100,true,25)},
        {"Acoustic Guitar",preset(-20,2.5f,22,150,9,3,2,100,true,100)},
        {"Electric Guitar",preset(-18,3,16,130,6,3,0,100,true,85)},
        {"Synth Control",preset(-16,3,8,150,5,2,0,100,false,35)},
        {"Master Glue",preset(-12,1.8f,30,220,10,1,3,100,true,100)},
        {"Soft Master",preset(-14,1.5f,40,320,14,1,3,100,true,110)},
        {"Clean Limiting",preset(-3,21,.01f,100,0,0,0,100,false,0,0,15)}
    }};
    return items;
}
}
