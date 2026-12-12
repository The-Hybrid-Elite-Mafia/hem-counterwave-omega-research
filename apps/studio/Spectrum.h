#pragma once
#include "core/numerics/Fft.h"
#include "apps/studio/PlaybackEngine.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace cw::studio {
// Sampled overview, never used for detection. Peak across channels avoids mid cancellation.
struct Spectrum {
    static constexpr int cols=768, rows=160, n=1024;
    const Track *track=nullptr,*minus=nullptr;
    double start=0,length=0;
    int completed=0;
    std::vector<double> window=fft::hann(n),power,frame=std::vector<double>(n);
    std::array<unsigned char,cols*rows*4> pixels{};
    static float magnitude(double powerValue,int bin){
        double full=(bin==0||bin==n/2)?n/2:n/4;
        return float(std::clamp(1.+10.*std::log10(std::max(1e-20,powerValue/(full*full)))/100.,0.,1.));
    }
    void advance(const Track* a,const Track* b,double t,double len,int count=32){
        if(!a)return;
        if(track!=a||minus!=b||start!=t||length!=len){
            start=t;length=len;track=a;minus=b;completed=0;pixels.fill(0);
        }
        for(;completed<cols&&count-->0;++completed){
            auto mid=static_cast<long long>((start+(completed+.5)*length/cols)*a->sampleRate);
            std::array<float,rows> levels{};
            for(int ch=0;ch<a->channels;++ch){
                for(int i=0;i<n;i++){
                    auto j=mid+i-n/2;
                    frame[i]=j>=0&&size_t(j)<a->frames?double(a->sample(size_t(j),ch))-(b?b->sample(size_t(j),ch):0.f):0;
                }
                fft::powerSpectrum(frame,window,power);
                for(int k=0;k<=n/2;k++){
                    int y=std::min(rows-1,k*rows/(n/2));
                    levels[y]=std::max(levels[y],magnitude(power[k],k));
                }
            }
            constexpr int palette[][3]={{5,10,15},{20,14,60},{92,14,154},{224,33,74},{255,149,6},{255,252,132}};
            for(int y=0;y<rows;y++){
                float value=levels[y]*5;
                int idx=std::min(4,int(value));
                auto p=&pixels[4*((rows-y-1)*cols+completed)];
                for(int c=0;c<3;c++)p[c]=static_cast<unsigned char>(std::lerp(float(palette[idx][c]),float(palette[idx+1][c]),value-float(idx)));
                p[3]=255;
            }
        }
    }
};
}
