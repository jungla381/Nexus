#pragma once
#include "Dsp.h"
namespace vox {
struct Preset { const char* name; float ratio,threshold,body,air,drive,space,width,delay; };
inline constexpr std::array<Preset,40> presets{{
 {"Modern Trap Lead",4,-23,1,3,5,8,8,9},{"Melodic Trap",3,-21,1,4,3,15,12,10},
 {"Dark Trap",4,-22,3,-2,7,10,5,10},{"Aggressive Drill",6,-25,2,1,10,5,3,8},
 {"UK Drill",5,-24,0,2,8,5,3,12},{"Spanish Drill",4.5f,-23,1,2.5f,6,6,4,9},
 {"Hard Tune",4,-23,0,3,3,8,10,12},{"Street Rap",5,-25,2,0,8,3,0,4},
 {"Deep Rap Vocal",4,-22,3,-1,6,6,2,5},{"Reggaeton Clean",3.5f,-21,1,3,3,9,10,8},
 {"Reggaeton Bright",4,-22,0,5,4,10,12,10},{"Latin Urban",3.5f,-21,2,2,5,12,12,9},
 {"Perreo Vocal",5,-24,1,4,6,6,8,12},{"Romantic Reggaeton",3,-20,1,3,3,17,14,12},
 {"Urban Main Vocal",4,-23,1,3,4,9,8,10},{"Modern Pop",3,-21,0,4,3,10,10,6},
 {"Radio Ready",4,-24,1,3,4,8,8,8},{"Emotional Pop",2.5f,-19,1,3,2,18,14,11},
 {"Smooth R&B",3,-22,2,2,4,15,18,11},{"Airy R&B",2.5f,-19,0,6,2,18,20,13},
 {"Intimate Vocal",2,-18,2,1,2,4,0,0},{"Powerful Pop Vocal",4,-24,1,3,6,9,10,6},
 {"Pop Rock Lead",4,-23,1,2,6,8,7,5},{"Emo Rock",5,-24,0,1,10,12,12,12},
 {"Indie Vocal",2.7f,-20,1,0,7,15,17,7},{"Rock Grit",6,-26,1,-1,14,6,4,2},
 {"Alternative Voice",3,-21,0,0,8,13,16,9},{"Robotic Voice FX",6,-25,-4,1,12,7,15,15},
 {"Telephone Vocal",4,-24,-8,-8,10,2,0,4},{"Vintage Voice",3,-20,2,-3,10,12,8,5},
 {"Wide Doubles",4,-22,-1,3,3,14,55,17},{"Backing Vocals",3,-21,-1,2,3,20,40,12},
 {"Atmospheric Adlibs",3,-20,-2,4,4,35,45,25},{"Dark Adlibs",4,-22,2,-4,8,25,30,20},
 {"Whisper Vocal",2,-24,-1,3,1,10,12,6},{"Natural Studio",2,-18,0,1,1,5,0,0},
 {"Soft Correction FX",2.5f,-19,0,2,1,8,5,2},{"Dry Studio Vocal",2.7f,-21,0,1,1,0,0,0},
 {"Live Vocal",4,-25,0,2,3,3,0,0},{"Bright Studio Vocal",3,-20,0,6,3,6,5,4}
}};
inline Values presetValues(size_t index){
 index=std::min(index,presets.size()-1);
 const auto& q=presets[index];auto v=defaults();
 v[CompRatio]=q.ratio;v[CompThreshold]=q.threshold;v[CompMakeup]=clamp((q.ratio-1)*.8f,0,5);
 v[Body]=q.body;v[Air]=q.air;v[SatDrive]=q.drive;v[SatMix]=q.drive>10?40:25;
 v[RevOn]=q.space>0;v[RevMix]=q.space;v[RevDecay]=.65f+q.space*.035f;
 v[DoubOn]=q.width>0;v[DoubMix]=q.width;v[DelOn]=q.delay>0;v[DelMix]=q.delay;
 v[CompMode]=(index==3||index==25)?1:(index==18||index==20)?2:0;
 v[ExOn]=q.air>3;v[ExAmount]=clamp(q.air*7,0,45);
 if(index==28){v[HPFreq]=280;v[EdgeFreq]=3500;v[EdgeGain]=-8;v[SatMode]=3;}
 if(index==27){v[SatMode]=4;v[EdgeGain]=-4;}
 if(index==29){v[SatMode]=1;v[SatTone]=4000;}
 return v;
}
inline Values adapt(Values v,const Analysis& a){
 const float rms=a.rms.load(), pk=a.peak.load(),crest=clamp(pk-rms,0,30),dyn=a.dynamic.load(),n=a.noise.load();
 v[Input]=clamp(-19-rms,-12,12);
 v[GateThreshold]=clamp(n+7,-70,-35);v[NoiseFloor]=clamp(n,-80,-30);v[NoiseOn]=n>-65;v[NoiseAmount]=clamp((n+65)*.4f,0,12);
 v[HPFreq]=clamp(55+100*a.low.load(),55,145);v[MudGain]=clamp(-1-6*a.mid.load(),-5,0);
 v[MudFreq]=clamp(200+180*a.low.load(),200,380);v[EdgeGain]=clamp(-1-8*a.high.load(),-4,0);
 v[DeThreshold]=clamp(-32+18*a.high.load(),-32,-20);v[DeRange]=clamp(3+18*a.high.load(),3,9);
 v[CompThreshold]=clamp(v[CompThreshold]+.2f*(crest-12),-30,-14);
 v[CompRatio]=clamp(v[CompRatio]+(dyn-15)*.055f,1.8f,6);
 v[CompAttack]=clamp(7+crest*.65f,8,25);v[CompRelease]=clamp(70+dyn*2,80,170);
 v[CompMakeup]=clamp((crest-8)*.22f+(v[CompRatio]-1)*.6f,0,6);
 v[Air]=clamp(v[Air]+1-12*a.high.load(),-3,6);
 v[SatDrive]=clamp(v[SatDrive]+(crest-12)*.15f,0,10);
 v[ParMix]=clamp(8+dyn*.55f,8,26);v[Output]=clamp(-(v[CompMakeup]-2)*.5f,-3,2);v[LimInput]=0;
 return v;
}
}
