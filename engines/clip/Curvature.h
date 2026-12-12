#pragma once
#include "engines/clip/Clip.h"
#include <array>
namespace cw::clip {
enum class Decision { accepted, boundary, length, rail, shoulder, inconsistent, overshoot, shape };
struct Estimate {
    Decision reason=Decision::boundary;
    std::array<double,24> values{};
    bool ok() const {return reason==Decision::accepted;}
};
Estimate curvature(const AudioBuffer&,Peak);
struct Audit {
    std::array<size_t,8> events{};
    std::vector<Peak> extra;
};
Audit audit(const AudioBuffer&);
}
