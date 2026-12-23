#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <cstddef>

namespace knock {
inline float amp(float db) noexcept { return std::pow(10.f, db / 20.f); }
inline float db(float x) noexcept { return 20.f * std::log10(std::max(1.0e-9f, x)); }
inline float bound(float x, float lo, float hi) noexcept { return std::max(lo, std::min(hi, x)); }
// Positive attenuation in dB. The quadratic knee is continuous in value and slope.
inline float reduction(float level, float threshold, float ratio, float knee) noexcept {
    const float d = level - threshold;
    const float slope = ratio >= 20.999f ? 1.f : 1.f - 1.f / std::max(1.f, ratio);
    if (knee < 0.001f) return std::max(0.f,d) * slope;
    if (d <= -knee * .5f) return 0.f;
    if (d >= knee * .5f) return d * slope;
    const float k = d + knee * .5f;
    return slope * k * k / (2.f*knee);
}
struct Settings {
    float threshold=-18, ratio=3, attack=10, release=100, knee=4, makeup=0;
    float input=0, output=0, mix=100, lookahead=0, detectorHP=80, link=100, saturation=0;
    int mode=0;
    bool rms=false, autoGain=false, autoRelease=false, original=false;
};
class Dynamics {
public:
    void prepare(double sampleRate) {
        sr = std::max(1., sampleRate);
        latency = std::max(1, (int) std::ceil(sr * .020));
        const auto size = (size_t) latency + 1;
        for (auto& v : audio) v.assign(size, 0);
        for (auto& v : detect) v.assign(size, 0);
        reset();
    }
    void reset() noexcept {
        for (auto& v: audio) std::fill(v.begin(),v.end(),0);
        for (auto& v: detect) std::fill(v.begin(),v.end(),0);
        low={}; rmsState={}; gr={}; pos=0; gin=1; gout=1; wetMix=1; wetGain=1; originalMix=0;
    }
    int getLatency() const noexcept { return latency; }
    float gainReduction() const noexcept { return std::max(gr[0],gr[1]); }
    static float modeRatio(const Settings& s) noexcept { return s.ratio; }
    static float modeKnee(const Settings& s) noexcept {
        return s.mode == 2 ? std::max(8.f,s.knee) : s.mode == 3 ? std::max(3.f,s.knee) : s.knee;
    }
    // Main signal and (optionally) external sidechain. The caller provides one or two channels.
    std::array<float,2> process(std::array<float,2> x, std::array<float,2> sc,
                                 int channels, bool external, const Settings& s) noexcept {
        if (audio[0].empty()) return x;
        const int n = (int) audio[0].size();
        const int advance = (int) std::round(bound(s.lookahead,0,20)*sr*.001);
        const int detectorPos = (pos + n - std::max(0,latency-advance)) % n;
        const int audioPos = (pos + n - latency) % n;
        const float smooth = 1.f-coeff(10.f);
        gin += smooth*(amp(s.input)-gin);
        gout += smooth*(amp(s.output)-gout);
        wetMix += smooth*(bound(s.mix*.01f,0,1)-wetMix);
        originalMix += smooth*((s.original?1.f:0.f)-originalMix);
        const float autoMake = s.autoGain ? std::min(18.f,reduction(-6.f,s.threshold,s.ratio,modeKnee(s))*.65f) : 0.f;
        wetGain += smooth*(amp(s.makeup+autoMake)-wetGain);
        const float hp = (float)std::exp(-6.283185307179586*bound(s.detectorHP,0.f,2000.f)/sr);
        const float rcoef=coeff(s.mode==3 ? 15.f : 10.f);
        std::array<float,2> level{}, delayed{};
        for(int c=0;c<channels;++c) {
            if (!std::isfinite(x[c])) x[c]=0;
            float v=external ? sc[c] : x[c]*gin;
            if(!std::isfinite(v)) v=0;
            low[c] += (1-hp)*(v-low[c]);
            if(s.detectorHP > 10.f) v -= low[c];
            rmsState[c] = rcoef*rmsState[c]+(1-rcoef)*v*v;
            const float rmsVal=std::sqrt(std::max(0.f,rmsState[c]));
            const float envelope=s.rms ? rmsVal : (s.mode==3 ? std::max(rmsVal, std::abs(v)*.75f) : std::abs(v));
            detect[c][pos]=envelope;
            audio[c][pos]=x[c];
            level[c]=detect[c][detectorPos];
            delayed[c]=audio[c][audioPos];
        }
        const float linked=channels==2?std::max(level[0],level[1]):level[0];
        for(int c=0;c<channels;++c){
            const float detected=level[c]+s.link*.01f*(linked-level[c]);
            const float desired=reduction(db(detected),s.threshold,modeRatio(s),modeKnee(s));
            // FET: much faster envelope. Optical: slower onset and dual-rate recovery.
            // BUS: gentler onset with adaptive recovery, preserving transients.
            float a=s.attack,r=s.release;
            if(s.mode==1){a*=.38f;r*=.60f;}
            if(s.mode==2){a*=1.8f;r*=1.3f+std::min(gr[c],24.f)*.075f;}
            if(s.mode==3){a*=1.25f;r*=1.f+std::min(gr[c],24.f)*.025f;}
            if(s.autoRelease) r*=.55f+std::min(gr[c],24.f)*.08f;
            const float k=coeff(desired>gr[c]?a:r);
            gr[c]=k*gr[c]+(1-k)*desired;
            if(gr[c]<1.0e-12f)gr[c]=0;
            float dry=delayed[c]*gin;
            float wet=dry*amp(-gr[c])*wetGain;
            const float sat=bound(s.saturation*.01f+(s.mode==1?.075f:0.f),0.f,1.f);
            if(sat>.0001f) { const float drive=1.f+sat*3.f; const float colored=std::tanh(wet*drive)/drive; wet+=(colored-wet)*sat; }
            const float processed=(dry+(wet-dry)*wetMix)*gout;
            x[c]=processed+(delayed[c]-processed)*originalMix;
        }
        if(channels==1) gr[1]=0;
        pos=(pos+1)%n;
        return x;
    }
private:
    float coeff(float ms) const noexcept {
        return (float) std::exp(-1./(std::max(.005f,ms)*.001*sr));
    }
    double sr=48000;
    int latency=960,pos=0;
    std::array<std::vector<float>,2> audio,detect;
    std::array<float,2> low{},rmsState{},gr{};
    float gin=1,gout=1,wetMix=1,wetGain=1,originalMix=0;
};
}
