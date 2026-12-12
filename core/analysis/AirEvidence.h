#pragma once
#include <array>
#include <cstddef>
#include <vector>

namespace cw::air {
struct Observation {
    double level=-200, flat=0;
};
using Frame=std::array<Observation,3>;
struct Band {
    double floor=-200, quietSpread=0, spread=0, flat=0;
    bool steady=false, stableFloor=false;
};
struct Evidence {
    std::array<Band,3> bands{};
    size_t frames=0;
    bool review=false, underBursts=false;
};
Frame observe(const std::vector<double>& power,double rate,size_t fftSize);
Evidence summarize(const std::vector<Frame>& frames);
}
