#include "../Source/Engine.h"
#include <iostream>
#define CHECK(x) if(!(x)){std::cerr<<"Failed line "<<__LINE__<<"\n";return 1;}
int main(){
 for(int k=0;k<20;++k) for(int i=0;i<1000;++i){auto v=pulse::preset(k,i/1000.f);CHECK(v>=0&&v<=1.00001f)}
 for(double sr:{44100.,48000.,96000.,192000.}){pulse::Split s;for(int i=0;i<10000;++i){float x=std::sin(float(i)*.07f);auto b=s.process(x,pulse::coeff(120,sr),pulse::coeff(2000,sr));CHECK(std::abs(b[0]+b[1]+b[2]-x)<.00001f)}}
 std::array<float,16> p{};for(int i=0;i<16;++i)p[i]=i/15.f; CHECK(pulse::curve(p,0,1)==0);CHECK(pulse::curve(p,1,1)==1);CHECK(pulse::gain(0,1,1)==0);CHECK(pulse::gain(0,1,0)==1);
 std::cout<<"PULSE: DSP math checks passed\n";
}
