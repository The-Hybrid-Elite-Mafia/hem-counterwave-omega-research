#include "engines/fizz/Fizz.h"
#include "core/continuum/Survey.h"
#include "core/numerics/Fft.h"
#include "engines/gap/Gap.h"
#include <algorithm>
#include <cmath>
#include <sstream>
namespace cw::omega {
Survey scan(const AudioBuffer& x,const std::string& sha,Control& ctl){
    if(x.channels()<1||x.channels()>2||!x.frames()||!(x.sampleRate()>=8000 && x.sampleRate()<=192000))
        throw std::invalid_argument("Requires mono or stereo, 8-192 kHz.");
    for(int c=0;c<x.channels();++c) for(double v:x.channel(c))
        if(!std::isfinite(v)||std::abs(v)>64) throw std::invalid_argument("Invalid sample or extreme level");
    Survey s;
    s.facts=analyzeSong(x,sha);
    s.gaps=gap::detect(x);
    ctl.percent=50;
    const size_t n=x.sampleRate()>96000?4096:x.sampleRate()>48000?2048:1024;
    auto w=fft::hann(n);
    s.hop=size_t(x.sampleRate()/4);
    std::vector<double> frame(n),p;
    std::vector<std::vector<air::Frame>> observations;
    for(size_t a=0;a<x.frames();a+=s.hop){
        if(ctl.stop) throw std::runtime_error("Scan cancelled");
        observations.emplace_back();
        motion::Tracker tracks[2];
        Cell m; m.start=a;
        auto end=std::min(a+s.hop,x.frames());
        double ll=0,rr=0,lr=0;
        for(size_t i=a;i<end;++i){
            double l=x.channel(0)[i],r=x.channel(x.channels()-1)[i];
            ll+=l*l;rr+=r*r;lr+=l*r;
        }
        m.correlation=lr/std::max(1e-30,std::sqrt(ll*rr));
        double all=0,high=0,logSum=0,count=0,peaks=0,windows=0;
        for(size_t j=a;j<end;j+=n/2) for(int c=0;c<x.channels();++c){
            size_t len=std::min(n,x.frames()-j);
            std::copy_n(x.data(c)+j,len,frame.begin());
            std::fill(frame.begin()+len,frame.end(),0);
            fft::powerSpectrum(frame,w,p);
            if(x.sampleRate()>=36000&&len==n){
                observations.back().push_back(air::observe(p,x.sampleRate(),n));
                ++m.highFrames;
                m.diffuseFrames+=fizz::diffuse(observations.back().back());
                tracks[c].observe(p,x.sampleRate());
            }
            double peak=0;
            for(size_t k=1;k<p.size();++k){
                double hz=double(k)*x.sampleRate()/double(n);
                all+=p[k];
                m.bands[std::min<size_t>(15,(k-1)*32/n)]+=p[k];
                if(hz>=5000 && hz<=18000){ high+=p[k];logSum+=std::log(1e-25+p[k]);++count; }
                if(hz>=2000&&hz<=14000&&k>=4&&k+4<p.size()&&p[k]>1e-5)
                    peak=std::max(peak,2*p[k]/(1e-15+p[k-4]+p[k+4]));
            }
            peaks+=10*std::log10(1+peak);++windows;
        }
        m.high=high/std::max(1e-20,all);
        m.flat=count>0&&high>1e-15?std::exp(logSum/count)*count/high:0;
        m.prominence=peaks/windows;
        for(auto& v:m.bands)v/=std::max(all,1e-20);
        if(all>1e-4){
            if(m.high>.008&&m.flat>.08)m.flags|=Haze;
            if(m.high>.05&&m.flat>.01)m.flags|=Ess;
            if(m.prominence>25)m.flags|=Ring;
        }
        if(end-a==s.hop){
            auto rank=[](const motion::Result& r){return 10000*int(r.drift)+1000*int(r.moving)+r.tracked;};
            for(int c=0;c<x.channels();++c){
                auto t=tracks[c].finish(c);
                if(c==0||rank(t)>rank(m.motion))m.motion=t;
            }
        }
        s.map.push_back(m);
        ctl.percent=int(50+50*end/x.frames());
    }
    // Use the closest eight complete cells. An incomplete last cell gets no verdict.
    const size_t full=x.frames()/s.hop;
    if(full>=8&&x.sampleRate()>=36000)for(size_t i=0;i<full;++i){
        if(ctl.stop)throw std::runtime_error("Cancelled");
        size_t lo=std::min(i>=3?i-3:0,full-8);
        std::vector<air::Frame> frames;
        for(size_t j=lo;j<lo+8;++j)frames.insert(frames.end(),observations[j].begin(),observations[j].end());
        s.map[i].air=air::summarize(frames);
        ++s.assessed;
        s.floorCount+=s.map[i].air.underBursts;
        s.steadyCount+=s.map[i].air.review;
    }
    for(const auto& e:s.facts.clicks.events) if(isRepairable(e)&&e.peakScore>=10)
        s.map.at(e.start/s.hop).flags|=Impulse;
    for(auto& e:s.gaps)s.map.at(e.start/s.hop).flags|=Gap;
    s.peaks=clip::detect(x);
    s.extension=clip::audit(x);
    s.sparsePeaks=clip::sparseRuns(x);
    for(auto peak:s.sparsePeaks)s.map.at(peak.start/s.hop).flags|=Sparse;
    for(auto peak:s.extension.extra)s.map.at(peak.start/s.hop).flags|=Extended;
    for(auto peak:s.peaks)s.map.at(peak.start/s.hop).flags|=Clip;
    for(auto& m:s.map)s.available|=m.flags;
    return s;
}
std::string Survey::json() const{
    std::ostringstream o;
    o<<"{\"analysis\":"<<toJson(facts)<<",\"eligible_bits\":"<<available<<",\"gap_channel_start_length\":[";
    bool comma=false;
    for(auto& g:gaps){if(comma)o<<",";comma=true;o<<"["<<g.channel<<","<<g.start<<","<<g.length<<"]";}
    o<<"],\"clip_candidate_channel_start_length\":[";
    comma=false;
    for(auto p:peaks){if(comma)o<<",";comma=true;o<<"["<<p.channel<<","<<p.start<<","<<p.length<<"]";}
    o<<"],\"extended_channel_start_length\":[";
    comma=false;
    for(auto peak:extension.extra){if(comma)o<<",";comma=true;o<<"["<<peak.channel<<","<<peak.start<<","<<peak.length<<"]";}
    o<<"],\"extension_counts\":{";
    const char* keys[]={"accepted","boundary","length","rail","shoulder","inconsistent","overshoot","shape"};
    for(size_t j=0;j<extension.events.size();j++)o<<(j?",":"")<<"\""<<keys[j]<<"\":"<<extension.events[j];
    o<<"},\"sparse_channel_start_length\":[";
    comma=false;
    for(auto peak:sparsePeaks){if(comma)o<<",";comma=true;o<<"["<<peak.channel<<","<<peak.start<<","<<peak.length<<"]";}
    o<<"],\"air_assessed\":"<<assessed<<",\"steady_review\":"<<steadyCount<<",\"floor_review\":"<<floorCount<<",\"cells\":[";
    comma=false;
    for(auto& m:map){
        if(comma)o<<",";
        comma=true;
        o<<"{\"sample\":"<<m.start<<",\"hf_fraction\":"<<m.high<<",\"flatness\":"<<m.flat
         <<",\"prominence_db\":"<<m.prominence<<",\"correlation\":"<<m.correlation<<",\"bits\":"<<m.flags<<",\"band_power_fraction\":[";
        for(int i=0;i<16;++i)o<<(i?",":"")<<m.bands[i];
        o<<"],\"air_frames\":"<<m.air.frames<<",\"steady_review\":"<<(m.air.review?"true":"false")<<",\"floor_review\":"<<(m.air.underBursts?"true":"false")<<",\"air_bands\":[";
        if(m.air.frames)for(size_t b=0;b<3;b++){
            const auto& v=m.air.bands[b];
            if(b)o<<",";
            o<<"{\"p10_dbfs\":"<<v.floor<<",\"quiet_spread_db\":"<<v.quietSpread<<",\"spread_db\":"<<v.spread<<",\"flatness\":"<<v.flat<<",\"steady\":"<<(v.steady?"true":"false")<<"}";
        }
        const auto& t=m.motion;
        o<<"],\"diffuse_frames\":"<<m.diffuseFrames<<",\"high_frames\":"<<m.highFrames<<",\"motion\":{"
          <<"\"channel\":"<<t.channel
          <<",\"frames\":"<<t.frames
          <<",\"tracked\":"<<t.tracked
          <<",\"paired\":"<<t.paired
          <<",\"lowHz\":"<<t.lowHz
          <<",\"highHz\":"<<t.highHz
          <<",\"excursionHz\":"<<t.excursionHz
          <<",\"relativeCents\":"<<t.relativeCents
          <<",\"moving\":"<<t.moving
          <<",\"drift\":"<<t.drift
          <<"}}";
    }
    return o.str()+"]}";
}
}
