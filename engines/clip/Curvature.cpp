#include "engines/clip/Curvature.h"
#include <cmath>

namespace cw::clip {
Estimate curvature(const AudioBuffer& x,Peak p){
    using enum Decision;
    if(!p.length||p.length>24)return {length};
    if(p.channel<0||p.channel>=x.channels()||p.start<2||p.start>=x.frames()||
       x.frames()-p.start<p.length+2)return {boundary};
    const auto& v=x.channel(p.channel);
    double sign=std::copysign(1.,v[p.start]),limit=sign*v[p.start];
    if(!(limit>=.99996&&limit<=1.))return {rail};
    for(size_t j=1;j<p.length;j++)if(v[p.start+j]!=v[p.start])return {rail};
    size_t a=p.start-1,b=p.start+p.length;
    double l=sign*v[a],r=sign*v[b],u=sign*v[a-1],w=sign*v[b+1];
    if(!(u>.1&&w>.1&&l<limit&&r<limit&&l-u>.0001&&r-w>.0001))return {shoulder};
    // The normal equations for minimum squared second differences are fourth
    // differences of zero. Interpolate the four fixed samples in Newton form.
    const double d=double(p.length+1),s=l-u,m=(r-l)/d;
    const double h=(m-s)/(d+1),k=((w-r-m)/(d+1)-h)/(d+2);
    Estimate out{accepted};
    double previous=l,previousSlope=s;
    for(size_t j=0;j<=p.length;j++){
        double t=double(j+1);
        double z=j==p.length?r:l+t*(s+(t+1)*(h+(t-d)*k));
        if(!std::isfinite(z)|| (j<p.length&&z<=limit))return {inconsistent};
        if(z>limit+.20)return {overshoot};
        if(z-previous>previousSlope+1e-10)return {shape};
        previousSlope=z-previous;
        previous=z;
        if(j<p.length)out.values[j]=sign*z;
    }
    if(w-r>previousSlope+1e-10)return {shape};
    return out;
}
Audit audit(const AudioBuffer& x){
    Audit result;
    for(int c=0;c<x.channels();c++){
        const auto& v=x.channel(c);
        for(size_t i=0;i<v.size();){
            if(std::abs(v[i])<.99996||std::abs(v[i])>1.){++i;continue;}
            auto start=i++;
            while(i<v.size()&&v[i]==v[start])++i;
            Peak p{c,start,i-start};
            // Single samples are indistinguishable from clean peaks without
            // additional evidence. Keep them in the audit only.
            if(p.length==1){++result.events[size_t(Decision::length)];continue;}
            if(fit(x,p))continue;
            auto candidate=curvature(x,p);
            ++result.events[size_t(candidate.reason)];
            if(candidate.ok())result.extra.push_back(p);
        }
    }
    return result;
}
}
