#pragma once
#include "core/audio/AudioBuffer.h"
#include <array>
#include <cmath>
#include <algorithm>

namespace cw::residual {
// Index follows the existing approval bits. Signal polarity is always new minus old.
inline constexpr int count = 8;
inline constexpr const char* tags[count] = {"HAZE","ESS","RING","CLICK","GAP","CLIP","EXTENDED","SPARSE"};
struct Ledger {
    std::array<std::vector<float>,count> audio;
    double maxError = 0;
    void reset(const AudioBuffer& in, unsigned mask) {
        maxError = 0;
        for(int k=0;k<count;++k){
            audio[k].clear();
            if(mask & (1u<<k)) audio[k].resize(in.frames()*size_t(in.channels()));
        }
    }
    void add(int k, size_t index, double delta) {
        auto& v=audio.at(size_t(k)).at(index);
        v=float(double(v)+delta);
    }
    // Check against the actual float preview, including its final rounding.
    void verify(const AudioBuffer& in,const AudioBuffer& out) {
        if(!in.sameShape(out)||in.sampleRate()!=out.sampleRate())throw std::runtime_error("Residual alignment failed");
        for(int c=0;c<in.channels();++c)for(size_t i=0;i<in.frames();++i){
            const double before=in.channel(c)[i], after=double(float(out.channel(c)[i]));
            double sum=0, scale=std::abs(before)+std::abs(after);
            for(const auto& channel:audio)if(!channel.empty()){
                const double v=channel.at(i*size_t(in.channels())+size_t(c));
                sum+=v;
                scale+=std::abs(v);
            }
            const double error=std::abs((after-before)-sum);
            if(!std::isfinite(error)||error>5e-7*std::max(1.,scale))
                throw std::runtime_error("Individual corrections failed the sum check");
            maxError=std::max(maxError,error);
        }
    }
};
}
