#pragma once
#include <algorithm>
#include <array>
#include <cmath>
namespace pulse {
constexpr float pi = 3.14159265358979323846f;
inline float clip(float x,float lo=0,float hi=1) { return std::clamp(x,lo,hi); }
inline float finite(float x) {return std::isfinite(x)?x:0.f;}
inline float wrap(float x){return x-std::floor(x);}
inline float db(float x){return std::pow(10.f,x/20.f);}
inline float timeCoeff(float ms,double sr){return std::exp(-1.f/(std::max(.01f,ms)*.001f*float(sr)));}
constexpr std::array<const char*,20> names={"Tight Kick","Soft Duck","Hard Duck","Deep Pump","Smooth Pump","Short Kick","Long Kick","EDM Pump","House Groove","Techno Drive","Trap 808","Drill 808","Reggaeton Bass","Hip Hop Groove","Drum and Bass","Gentle Duck","Sub Bass Focus","Rhythmic Gate","Synth Pulse","Creative Stutter"};
constexpr std::array<float,20> widths={.35f,.48f,.64f,.85f,.95f,.2f,.77f,.9f,.65f,.4f,.55f,.42f,.63f,.28f,.22f,.62f,.72f,.55f,.72f,.85f};
inline float preset(int k,float phase){
 k=std::clamp(k,0,19); const float t=wrap(phase), w=widths[size_t(k)];
 if(k>=17){const int pulses=k==17?2:(k==18?3:4);return std::pow(.5f-.5f*std::cos(2*pi*t*pulses),k==19?0.25f:1.6f);}
 float x=clip(t/w);
 switch(k%4){case 0:return x*x*(3-2*x);case 1:return std::sin(x*pi*.5f);case 2:return x*x;default:return 1-std::pow(1-x,3.f);}
}
inline float curve(const std::array<float,16>& points,float phase,float smooth){
 float pos=clip(phase)*15; int a=std::min(14,int(pos));float t=pos-a; t=t+(t*t*(3-2*t)-t)*clip(smooth);return clip(points[size_t(a)]+(points[size_t(a+1)]-points[size_t(a)])*t);
}
struct Split {
 float low=0, mid=0;
 void reset(){low=mid=0;}
 std::array<float,3> process(float x,float a,float b){low+=(x-low)*a;mid+=(x-mid)*b;return {low,mid-low,x-mid};}
};
inline float coeff(float hz,double sr){return 1-std::exp(-2*pi*std::min(hz,float(sr)*.45f)/float(sr));}
inline float gain(float shape,float depth,float mix){return 1-(1-clip(shape))*clip(depth)*clip(mix);}
}
