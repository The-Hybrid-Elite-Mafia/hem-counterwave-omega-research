#include "engines/gap/Gap.h"
#include "engines/declick/ArInterpolators.h"
#include <algorithm>
#include <cmath>
namespace cw::gap {
std::vector<DetectedEvent> detect(const AudioBuffer& b){
    std::vector<DetectedEvent> events;
    for(int c=0;c<b.channels();++c){
        const auto& x=b.channel(c);
        for(size_t i=0;i<x.size();){
            if(x[i]!=0){++i;continue;}
            auto a=i;
            while(i<x.size() && x[i]==0) ++i;
            if(i-a<4 || i-a>std::min<size_t>(96,size_t(.001*b.sampleRate())) ||
               a<512 || x.size()-i<512 || std::min(std::abs(x[a-1]),std::abs(x[i]))<.003) continue;
            events.push_back({c,a,i-a,0,0,"suspected-gap",""});
        }
    }
    return events;
}
bool fill(const AudioBuffer& b,const DetectedEvent& e,AudioBuffer& out){
    if(!b.sameShape(out)||b.sampleRate()!=out.sampleRate()||e.channel<0||e.channel>=b.channels()||
       e.start<512||e.start>b.frames()||e.length<4||e.length>96||b.frames()-e.start<512+e.length) return false;
    const auto& x=b.channel(e.channel);
    for(auto i=e.start;i<e.start+e.length;++i) if(x[i]!=0) return false;
    declick::GapRequest g{e.start,e.length,24,512};
    auto a=declick::reconstructGap(x,{},g,declick::Method::Lsar);
    auto f=declick::reconstructGap(x,{},g,declick::Method::ForwardBackwardAr);
    if(!a.ok||!f.ok) return false;
    double pk=0;
    for(auto j=e.start-512;j<e.start+e.length+512;++j) pk=std::max(pk,std::abs(x[j]));
    for(size_t i=0;i<e.length;++i)
        if(!std::isfinite(a.estimate[i]+f.estimate[i])||std::abs(a.estimate[i])>1.1*pk||
           std::abs(a.estimate[i]-f.estimate[i])>.12*pk) return false;
    std::copy(a.estimate.begin(),a.estimate.end(),out.data(e.channel)+e.start);
    return true;
}
}
