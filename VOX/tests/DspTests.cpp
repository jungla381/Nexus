#include "Dsp.h"
#include "PresetManager.h"
#include <iostream>
#include <cstdlib>
static void require(bool p,const char* why){if(!p){std::cerr<<"FAIL "<<why<<'\n';std::exit(1);}}
int main(){
 using namespace vox;
 require(std::abs(compressionDb(-10,-20,4,0)+7.5f)<.001f,"compression curve");
 require(std::abs(compressionDb(-30,-20,4,6))<.001f,"compression below threshold");
 for(double sr:{44100.,48000.,96000.,192000.})for(int nc:{1,2}){
  Engine e;e.prepare(sr,nc);
  std::array<float,513> left{},right{};float* b[]{left.data(),right.data()};
  auto p=defaults();p[Bypass]=1;
  for(size_t i=0;i<left.size();++i)left[i]=.4f*std::sin(float(i)*.08f);
  auto copy=left;e.process(b,nc,513,p);
  require(left==copy,"exact bypass");
  e.prepare(sr,nc);p[Bypass]=0;p[LimCeiling]=-3;p[LimInput]=18;
  for(int z=0;z<80;++z){
   for(size_t i=0;i<left.size();++i){left[i]=std::sin(float(z*513+i)*.15f)*.9f;right[i]=-left[i];}
   int len=z%2?513:31;e.process(b,nc,len,p);
   for(int i=0;i<len;++i){require(std::isfinite(left[size_t(i)]),"finite output");require(std::abs(left[size_t(i)])<=gain(-3)+.0001f,"limiter ceiling");}
  }
 }
 Engine e;e.prepare(44100,1);auto p=defaults();p[Bypass]=1;std::array<float,512> b{};float* channels[]{b.data()};e.analysis.start();
 for(int n=0;n<100;++n)e.process(channels,1,512,p);
 require(e.analysis.progress.load()==0,"silence does not accumulate");
 for(int n=0;n<1000&&e.analysis.state.load()!=3;++n){for(size_t i=0;i<b.size();++i)b[i]=.25f*std::sin(float(n*512+i)*.03f);e.process(channels,1,512,p);}
 require(e.analysis.state.load()==3,"active analysis completed");
 require(e.analysis.rms.load()<-13&&e.analysis.rms.load()>-17,"RMS estimate");
 auto res=adapt(presetValues(0),e.analysis);require(res[CompRatio]>=1.8f&&res[CompRatio]<=6,"auto ratio limited");
 for(size_t i=0;i<presets.size();++i){auto v=presetValues(i);for(size_t j=0;j<v.size();++j)require(v[j]>=defs[j].lo&&v[j]<=defs[j].hi,"preset values valid");}
 std::cout<<"VOX DSP tests passed.\n";
}
