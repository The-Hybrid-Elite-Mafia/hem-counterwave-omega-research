#pragma once
#include "core/analysis/AirEvidence.h"
#include "core/audio/AudioBuffer.h"
namespace cw::fizz {
inline bool diffuse(const air::Frame& f){
    int votes=0;
    for(auto b:f)votes+=b.level>=-58&&b.flat>=.40;
    return votes>=2;
}
enum class Method { Power, Local };
AudioBuffer candidate(const AudioBuffer&, Method, double strength);
}
