#include "engines/fizz/Fizz.h"
#include "core/numerics/Stft.h"
#include <algorithm>
#include <cmath>
namespace cw::fizz {
AudioBuffer candidate(const AudioBuffer& x, Method method, double strength){
    if(!(strength>=0&&strength<=1)||x.channels()<1||x.channels()>2||!x.frames()
        ||x.sampleRate()!=48000||x.frames()>480000
        ||(method!=Method::Power&&method!=Method::Local))throw std::invalid_argument("Fizz fixture parameters");
    for(int c=0;c<x.channels();++c)for(double v:x.channel(c))
        if(!std::isfinite(v)||std::abs(v)>64)throw std::invalid_argument("Invalid input");
    if(!strength)return x;
    constexpr size_t n=1024, h=256, lo=128, hi=384;
    std::vector<stft::Spectrogram> s;
    for(int c=0;c<x.channels();++c)s.push_back(stft::analyze(x.channel(c),48000,n,h));
    const size_t count=s[0].frames;
    std::vector<std::vector<double>> p(count,std::vector<double>(513));
    std::vector<double> energy(count),score(count);
    for(size_t i=0;i<count;i++){
        bool all=true;
        for(auto& ch:s){
            std::vector<double> v(513);
            for(size_t k=0;k<513;++k){
                v[k]=std::norm(ch.at(i,k));
                p[i][k]+=v[k]/double(s.size());
            }
            all=all&&diffuse(air::observe(v,48000,n));
        }
        for(size_t k=lo;k<hi;k++)energy[i]+=p[i][k];
        score[i]=all?1.:0.;
    }
    for(size_t i=0;i<count;i++){
        double support=0;
        size_t a=i>20?i-20:0,b=std::min(count,i+21);
        for(size_t j=a;j<b;++j)support+=score[j];
        double weight=score[i]*std::clamp((support/double(b-a)-.55)/.35,0.,1.);
        for(size_t j=std::max<size_t>(1,i>6?i-6:0);j<std::min(count,i+3);++j)
            if(energy[j]>2.5*energy[j-1]+1e-9)weight=0;
        for(size_t k=0;k<513;k++){
            double cut=0;
            if(weight>0&&k>=lo&&k<hi){
                double mean=0;
                for(size_t j=k-5;j<=k+5;j++)mean+=p[i][j]/11;
                double protect=std::clamp(2.-p[i][k]/(mean+1e-20),0.,1.);
                double edge=std::min({1.,double(k-lo)/12.,double(hi-k)/12.});
                if(method==Method::Power){
                    double floor=energy[i];
                    for(size_t j=a;j<b;++j)floor=std::min(floor,energy[j]);
                    cut=1-std::sqrt(std::max(.49,1-.6*floor/(256*p[i][k]+1e-20)));
                }else{
                    double temporal=0;
                    for(size_t j=a;j<b;++j)temporal+=p[j][k]/double(b-a);
                    cut=.30*mean/(temporal+mean+1e-20);
                }
                cut*=weight*protect*edge*strength;
            }
            for(auto& ch:s)ch.at(i,k)*=-cut;
        }
    }
    AudioBuffer y=x;
    for(int c=0;c<x.channels();++c){
        auto delta=stft::synthesize(s[size_t(c)]);
        for(size_t j=0;j<x.frames();++j)y.channel(c)[j]+=delta[j];
    }
    return y;
}
}
