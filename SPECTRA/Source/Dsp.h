#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace spectra {
constexpr double pi = 3.14159265358979323846;
constexpr int numBands = 24;
enum Type { bell, lowShelf, highShelf, lowCut, highCut, notch, bandPass };
enum Route { stereo, mid, side, left, right };
struct Settings {
  bool enabled = false, solo = false;
  int type = bell, route = stereo, slope = 1;
  double hz = 1000, gain = 0, q = 0.707, threshold = -24, range = 0, attack = 20, release = 120;
};
inline double toLinear(double db) { return std::pow(10.0, db/20.0); }
inline double toDb(double linear) { return 20.0*std::log10(std::max(1.0e-12, linear)); }
struct Coeff { double b0=1,b1=0,b2=0,a1=0,a2=0; };
inline Coeff makeCoeff(int type, double hz, double q, double db, double sr, bool onePole=false) {
  hz=std::clamp(hz,10.0,sr*0.49); q=std::clamp(q,0.1,40.0);
  const double w=2*pi*hz/sr, c=std::cos(w), s=std::sin(w), a=s/(2*q), A=std::pow(10.0, db/40.0);
  double b0=1,b1=0,b2=0,a0=1,a1=0,a2=0;
  if(onePole && (type==lowCut || type==highCut)) {
    const double k=std::tan(w/2), n=1/(1+k);
    if(type==lowCut){ b0=n; b1=-n; } else { b0=k*n; b1=b0; }
    a1=(k-1)*n; return {b0,b1,0,a1,0};
  }
  switch(type) {
    case bell: b0=1+a*A; b1=-2*c; b2=1-a*A; a0=1+a/A; a1=-2*c; a2=1-a/A; break;
    case lowCut: b0=(1+c)*0.5; b1=-(1+c); b2=b0; a0=1+a; a1=-2*c; a2=1-a; break;
    case highCut: b0=(1-c)*0.5; b1=1-c; b2=b0; a0=1+a; a1=-2*c; a2=1-a; break;
    case notch: b0=1; b1=-2*c; b2=1; a0=1+a; a1=-2*c; a2=1-a; break;
    case bandPass: b0=a; b1=0; b2=-a; a0=1+a; a1=-2*c; a2=1-a; break;
    case lowShelf: {
      const double beta=2*std::sqrt(A)*s*0.70710678118;
      b0=A*((A+1)-(A-1)*c+beta); b1=2*A*((A-1)-(A+1)*c); b2=A*((A+1)-(A-1)*c-beta);
      a0=(A+1)+(A-1)*c+beta; a1=-2*((A-1)+(A+1)*c); a2=(A+1)+(A-1)*c-beta; break; }
    case highShelf: {
      const double beta=2*std::sqrt(A)*s*0.70710678118;
      b0=A*((A+1)+(A-1)*c+beta); b1=-2*A*((A-1)+(A+1)*c); b2=A*((A+1)+(A-1)*c-beta);
      a0=(A+1)-(A-1)*c+beta; a1=2*((A-1)-(A+1)*c); a2=(A+1)-(A-1)*c-beta; break; }
  }
  return {b0/a0,b1/a0,b2/a0,a1/a0,a2/a0};
}
inline double magnitude(Coeff c,double hz,double sr) {
  const auto z=std::polar(1.0,-2*pi*hz/sr);
  return std::abs((c.b0+c.b1*z+c.b2*z*z)/(1.0+c.a1*z+c.a2*z*z));
}
inline int stages(const Settings& s) {
  if(s.type!=lowCut && s.type!=highCut) return 1;
  constexpr int counts[]={1,1,2,4,8};
  return counts[std::clamp(s.slope,0,4)];
}
inline Coeff stageCoeff(const Settings& s,double sr,int stage,double dynamic=0) {
  const auto n=stages(s);
  // Cascaded Butterworth sections for cuts of order >2.
  double q=s.q;
  if((s.type==lowCut || s.type==highCut) && n>1) q=1/(2*std::cos(pi*(2*stage+1)/(4*n)));
  return makeCoeff(s.type,s.hz,q,s.gain+dynamic,sr,s.slope==0 && (s.type==lowCut || s.type==highCut));
}
inline double response(const Settings& s, double hz, double sr,double dynamic=0) {
  if(!s.enabled) return 0;
  if(s.solo) return toDb(magnitude(makeCoeff(bandPass,s.hz,s.q,0,sr),hz,sr));
  double db=0; for(int i=0;i<stages(s);++i) db+=toDb(magnitude(stageCoeff(s,sr,i,dynamic),hz,sr)); return db;
}
struct Filter {
  Coeff coeff;
  double z1=0,z2=0;
  double process(double x) {
    const double y=coeff.b0*x+z1;
    z1=coeff.b1*x-coeff.a1*y+z2; z2=coeff.b2*x-coeff.a2*y;
    if(!std::isfinite(y)){ reset(); return x; }
    if(std::abs(z1)<1e-25) z1=0;
    if(std::abs(z2)<1e-25) z2=0;
    return y;
  }
  void reset(){ z1=z2=0; }
};
class Band {
public:
  void prepare(double rate) { sr=rate; reset(); }
  void reset() { for(auto &c: bank) for(auto& f:c)f.reset(); for(auto& f:detector)f.reset(); env=dynamic=smoothDynamic=0; step=0; initialized=false; }
  void update(Settings next) {
    if(!initialized || settings.type!=next.type || settings.route!=next.route || settings.slope!=next.slope || settings.solo!=next.solo || settings.enabled!=next.enabled) {
      reset(); smooth=next; settings=next; initialized=true; refresh(); return;
    }
    settings=next;
  }
  void process(float &l,float &r,bool mono,bool doSolo) {
    if(!settings.enabled || (doSolo && !settings.solo)) return;
    if(step++==0) refresh();
    if(step>=32) step=0;
    double L=l,R=r;
    double a=L,b=R;
    if(!mono && (settings.route==mid || settings.route==side)){ a=(L+R)*0.5; b=(L-R)*0.5; }
    const bool useA=mono || settings.route==stereo || settings.route==left || settings.route==mid;
    const bool useB=!mono && (settings.route==stereo || settings.route==right || settings.route==side);
    // Dynamic detector follows only the band-limited signal on selected channels.
    if(settings.range!=0 && !settings.solo && (settings.type==bell || settings.type==lowShelf || settings.type==highShelf)) {
      const double peak=std::max(useA?std::abs(detector[0].process(a)):0.0,useB?std::abs(detector[1].process(b)):0.0);
      const double alpha=peak>env?attackCoeff:releaseCoeff;
      env=alpha*env+(1-alpha)*peak;
      dynamic=settings.range*std::clamp((toDb(env)-settings.threshold)/18.0,0.0,1.0);
    } else dynamic=0;
    const int n=settings.solo?1:stages(settings);
    if(useA) for(int i=0;i<n;++i) a=bank[0][i].process(a);
    else if(doSolo) a=0;
    if(useB) for(int i=0;i<n;++i) b=bank[1][i].process(b);
    else if(doSolo) b=0;
    if(!mono && (settings.route==mid || settings.route==side)){ l=float(a+b); r=float(a-b); }
    else { l=float(a); r=mono?float(a):float(b); }
  }
  double dynamicGain() const { return smoothDynamic; }
private:
  void refresh() {
    // Smooth knob automation at a fixed 32-sample interval.
    const double mix=1-std::exp(-32.0/(0.008*sr));
    smooth.hz+=(settings.hz-smooth.hz)*mix; smooth.q+=(settings.q-smooth.q)*mix;
    smooth.gain+=(settings.gain-smooth.gain)*mix; smoothDynamic+=(dynamic-smoothDynamic)*mix;
    const auto dc=makeCoeff(bandPass,smooth.hz,smooth.q,0,sr);
    const auto n=settings.solo?1:stages(smooth);
    for(int k=0;k<2;++k) {
      detector[k].coeff=dc;
      for(int i=0;i<n;++i) bank[k][i].coeff=settings.solo?dc:stageCoeff(smooth,sr,i,smoothDynamic);
    }
    attackCoeff=std::exp(-1/(std::max(0.1,settings.attack)*0.001*sr));
    releaseCoeff=std::exp(-1/(std::max(1.0,settings.release)*0.001*sr));
  }
  double sr=48000,env=0,dynamic=0,smoothDynamic=0,attackCoeff=0,releaseCoeff=0;
  int step=0; bool initialized=false;
  Settings settings,smooth;
  std::array<std::array<Filter,8>,2> bank;
  std::array<Filter,2> detector;
};
}
