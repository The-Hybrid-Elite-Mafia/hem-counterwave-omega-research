#include "engines/clip/Clip.h"
#include <algorithm>
#include <cmath>
namespace cw::clip {
std::optional<Curve> fit(const AudioBuffer& x,Peak p){
    if(p.channel<0||p.channel>=x.channels()||p.start<3||p.start>=x.frames()||
       p.length<2||p.length>12||x.frames()-p.start<p.length+3)return {};
    const auto& v=x.channel(p.channel);
    const size_t a=p.start-1,b=p.start+p.length;
    const double rail=std::abs(v[p.start]),sign=std::copysign(1.,v[p.start]);
    if(!(rail>=.99996&&rail<=1.))return {};
    for(size_t i=p.start;i<b;++i)if(v[i]!=v[p.start])return {};
    double l=sign*v[a],r=sign*v[b],dl=l-sign*v[a-1],dr=r-sign*v[b+1];
    if(!(l<rail&&r<rail&&dl>.0001&&dr>.0001&&sign*v[a-2]>.45&&sign*v[b+2]>.45
         &&sign*v[a-2]<l-dl&&sign*v[b+2]<r-dr))return {};
    double span=double(b-a);
    Curve q{l,(r-l)/span,(dl+dr)/(2*(span+1)),span,sign};
    // Reject inconsistent curvature, steep attacks and large missing excursions.
    for(int k=1;k<=2;++k){
        double tol=(k==1?.12:.32)*std::min(dl,dr)+.0001;
        if(!(std::abs(q.at(-k)-v[a-size_t(k)])<=tol&&
             std::abs(q.at(span+k)-v[b+size_t(k)])<=tol))return {};
    }
    for(size_t i=1;i<=p.length;++i){
        double z=sign*q.at(double(i));
        if(!(z>=rail&&z<=rail+.08))return {};
    }
    return q;
}
std::vector<Peak> detect(const AudioBuffer& x){
    std::vector<Peak> result;
    for(int c=0;c<x.channels();++c){
        auto& v=x.channel(c);
        for(size_t i=0;i<v.size();){
            if(std::abs(v[i])<.99996){++i;continue;}
            size_t a=i++;
            while(i<v.size()&&v[i]==v[a])++i;
            Peak p{c,a,i-a};
            if(fit(x,p))result.push_back(p);
        }
    }
    return result;
}
}
