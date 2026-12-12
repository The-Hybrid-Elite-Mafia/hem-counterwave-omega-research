#include "core/analysis/Motion.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace cw::motion {
void Tracker::observe(const std::vector<double>& p,double rate){
    if(p.size()<257||!(rate>=36000&&rate<=192000)) throw std::invalid_argument("Motion spectrum");
    ++frames;
    const double n=2.*double(p.size()-1), step=rate/n;
    auto peak=[&](double lo,double hi,double share){
        auto a=size_t(std::ceil(lo/step)), z=size_t(std::ceil(hi/step));
        if(a>=z||z>=p.size())return 0.;
        double sum=0;
        auto k=a;
        for(auto j=a;j<z;++j){sum+=p[j];if(p[j]>p[k])k=j;}
        if(p[k]<.375*n*n*5e-7||p[k]<share*sum||p[k]<=p[k-1]||p[k]<p[k+1])return 0.;
        double l=std::log(p[k-1]+1e-30),m=std::log(p[k]+1e-30),r=std::log(p[k+1]+1e-30);
        double d=l-2*m+r;
        return step*(double(k)+(d<-1e-10?.5*(l-r)/d:0.));
    };
    double h=peak(6000,18000,.12);
    if(h==0)return;
    highs.push_back(h);
    last=std::max(last,highs.size()>1?std::abs(h-highs[highs.size()-2]):0.);
    double f=peak(300,1200,.25);
    if(f==0)return;
    double second=peak(2*f-65,2*f+65,.25);
    if(std::abs(second-2*f)>12)return;
    low+=f;
    ratios.push_back(1200*std::log2(h/f));
}
Result Tracker::finish(int ch) const{
    Result r;
    r.channel=ch;r.frames=int(frames);r.tracked=int(highs.size());r.paired=int(ratios.size());
    if(!r.tracked)return r;
    auto range=[](std::vector<double> v){
        std::sort(v.begin(),v.end());
        return v[9*(v.size()-1)/10]-v[(v.size()-1)/10];
    };
    for(double h:highs)r.highHz+=h/r.tracked;
    r.excursionHz=range(highs);
    if(r.paired){r.lowHz=low/r.paired;r.relativeCents=range(ratios);}
    bool continuous=frames>=16&&r.tracked*5>=frames*4&&last<=180;
    bool paired=r.paired*5>=frames*4;
    r.drift=continuous&&paired&&r.relativeCents>=35;
    r.moving=continuous&&r.excursionHz>=125&&(!paired||r.drift);
    return r;
}
}
