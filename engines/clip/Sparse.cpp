#include "engines/clip/Sparse.h"
#include "engines/clip/Curvature.h"
#include "core/numerics/Fft.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <numbers>
namespace cw::clip {
namespace {
constexpr int N=256,H=N/2;
using Block=std::array<double,N>;
using Spectrum=std::vector<std::complex<double>>;
const Block window=[]{
    Block a{};
    for(int i=0;i<N;i++)a[i]=std::sin(std::numbers::pi*(i+.5)/N);
    return a;
}();
bool eligible(const AudioBuffer& x,Peak p){
    if(p.channel<0||p.channel>=x.channels()||p.length<2||p.length>48||p.start<2||
       p.start>=x.frames()||x.frames()-p.start<p.length+2)return false;
    auto& v=x.channel(p.channel);
    auto a=p.start,b=a+p.length;
    double sign=std::copysign(1.,v[a]),rail=sign*v[a];
    if(!(rail>=.99996&&rail<=1.))return false;
    for(size_t i=a;i<b;i++)if(v[i]!=v[a])return false;
    double l=sign*v[a-1],r=sign*v[b];
    if(!(l<rail&&r<rail&&l>.3&&r>.3&&sign*v[a-2]<l&&sign*v[b+1]<r))return false;
    return !fit(x,p)&&!curvature(x,p).ok();
}
// Analysis SPADE on a windowed block. The DFT is unitary up to a common
// scale, so the consistency projection is pointwise after inverse FFT.
Block solve(const Block& observed,const Block& bound,SparseStats& stats){
    Spectrum u(N),ax(N),z(N),tmp(N);
    for(int i=0;i<N;i++)ax[i]=observed[i];
    fft::forward(ax);
    Block result{};
    std::array<int,H+1> indices;
    std::array<double,H+1> power;
    for(int it=0;it<24;it++){
        stats.iterations++;
        for(int i=0;i<=H;i++){
            indices[i]=i;
            power[i]=std::norm(ax[i]+u[i]);
        }
        int k=4+4*(it/3);
        std::nth_element(indices.begin(),indices.begin()+k,indices.end(),[&](int a,int b){
            return power[a]==power[b]?a<b:power[a]>power[b];
        });
        std::fill(z.begin(),z.end(),0.);
        for(int j=0;j<k;j++){
            int i=indices[j];
            z[i]=ax[i]+u[i];
            if(i>0&&i<H)z[N-i]=std::conj(z[i]);
        }
        for(int i=0;i<N;i++)tmp[i]=z[i]-u[i];
        fft::inverse(tmp);
        for(int i=0;i<N;i++){
            double v=observed[i];
            if(bound[i]>0)v=std::clamp(tmp[i].real(),v,v+bound[i]);
            if(bound[i]<0)v=std::clamp(tmp[i].real(),v+bound[i],v);
            ax[i]=result[i]=v;
        }
        fft::forward(ax);
        double err=0;
        for(int i=0;i<N;i++){
            auto d=ax[i]-z[i];
            err+=std::norm(d);
            u[i]+=d;
        }
        if(err<1e-12*N)break;
    }
    return result;
}
}
std::vector<Peak> sparseRuns(const AudioBuffer& x){
    std::vector<Peak> out;
    for(int c=0;c<x.channels();++c){
        auto& v=x.channel(c);
        for(size_t i=0;i<v.size();){
            if(std::abs(v[i])<.99996){++i;continue;}
            size_t a=i++;
            while(i<v.size()&&v[i]==v[a])++i;
            Peak p{c,a,i-a};
            if(eligible(x,p))out.push_back(p);
        }
    }
    return out;
}
SparseStats sparse(const AudioBuffer& x,const std::vector<Peak>& peaks,AudioBuffer& y,const std::atomic<bool>& stop){
    if(&x==&y||!x.sameShape(y)||x.sampleRate()!=y.sampleRate())throw std::invalid_argument("Sparse output mismatch");
    SparseStats stats;
    for(int c=0;c<x.channels();c++){
        const auto& v=x.channel(c);
        auto& dest=y.channel(c);
        // Two half-overlapping frames per sample. Accumulate differences
        // only at approved locations, so unchanged data never round trips.
        size_t next=0;
        for(auto p:peaks)if(p.channel==c){
            if(!eligible(x,p)||p.start<next)throw std::invalid_argument("Invalid sparse plan");
            next=p.start+p.length;
        }
        size_t first=0;
        while(first<peaks.size()&&peaks[first].channel<c)++first;
        for(size_t edge=0;edge<v.size()+H;edge+=H){
            if(stop)throw std::runtime_error("Cancelled");
            while(first<peaks.size()&&peaks[first].channel==c&&peaks[first].start+peaks[first].length+H<=edge)++first;
            if(first==peaks.size()||peaks[first].channel!=c)break;
            if(peaks[first].start>=edge+H)continue;
            Block obs{},bound{};
            for(size_t i=0;i<N;i++)if(edge+i>=H&&edge+i-H<v.size())obs[i]=window[i]*v[edge+i-H];
            for(size_t k=first;k<peaks.size()&&peaks[k].channel==c&&peaks[k].start<edge+H;k++){
                auto p=peaks[k];
                for(size_t j=p.start;j<p.start+p.length;j++)if(j+H>=edge&&j<edge+H){
                    size_t i=j+H-edge;
                    bound[i]=std::copysign(.25*window[i],v[j]);
                }
            }
            stats.windows++;
            auto frame=solve(obs,bound,stats);
            for(size_t i=0;i<N;i++)if(bound[i]!=0)dest[edge+i-H]+=window[i]*(frame[i]-obs[i]);
        }
        for(auto p:peaks)if(p.channel==c){
            auto a=p.start,b=a+p.length;
            double sign=std::copysign(1.,v[a]);
            bool valid=true;
            for(size_t j=a;j<b;++j){
                double delta=sign*(dest[j]-v[j]);
                if(!(delta>=0&&delta<=.25000001))valid=false;
            }
            if(!valid){std::copy_n(v.data()+a,p.length,dest.data()+a);stats.rejected++;}
            else for(size_t j=a;j<b;j++)stats.changed+=dest[j]!=v[j];
        }
    }
    return stats;
}
}
