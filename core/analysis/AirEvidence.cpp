#include "core/analysis/AirEvidence.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace cw::air {
Frame observe(const std::vector<double>& p,double rate,size_t n){
    if(n<4||p.size()!=n/2+1||!(rate>=36000&&rate<=192000))throw std::invalid_argument("Air analysis spectrum");
    Frame out;
    // One-sided band power, normalized by periodic Hann window energy.
    for(size_t b=0;b<3;++b){
        size_t first=size_t(std::ceil((6000.+4000.*double(b))*double(n)/rate));
        size_t end=size_t(std::ceil((10000.+4000.*double(b))*double(n)/rate));
        if(end<=first)continue;
        double sum=0,logs=0;
        for(size_t k=first;k<end;++k){
            sum+=p[k];logs+=std::log(std::max(p[k],1e-30));
        }
        double count=double(end-first);
        out[b].level=10*std::log10(std::max(1e-20,2*sum/(.375*double(n)*double(n))));
        if(sum>1e-18)out[b].flat=std::min(1.,std::exp(logs/count)*count/sum);
    }
    return out;
}
Evidence summarize(const std::vector<Frame>& frames){
    Evidence e;
    e.frames=frames.size();
    if(frames.empty())return e;
    int votes=0, floors=0;
    for(size_t b=0;b<3;b++){
        std::vector<double> level,flat;
        for(auto& f:frames){level.push_back(f[b].level);flat.push_back(f[b].flat);}
        std::sort(level.begin(),level.end());
        std::sort(flat.begin(),flat.end());
        auto last=frames.size()-1;
        auto& m=e.bands[b];
        m.floor=level[last/10];
        m.quietSpread=level[last/2]-m.floor;
        m.spread=level[9*last/10]-m.floor;
        m.flat=flat[last/2];
        m.steady=m.floor>=-65&&m.spread<=7&&m.flat>=.35;
        m.stableFloor=m.floor>=-65&&m.quietSpread<=3&&m.flat>=.35;
        floors+=m.stableFloor;
        votes+=m.steady;
    }
    e.review=votes>=2;
    e.underBursts=!e.review&&floors>=2;
    return e;
}
}
