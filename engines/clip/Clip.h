#pragma once
#include "core/audio/AudioBuffer.h"
#include <optional>
namespace cw::clip {
struct Peak { int channel; size_t start,length; };
struct Curve {
    double left,slope,bend,span,sign;
    double at(double t) const { return sign*(left+slope*t+bend*t*(span-t)); }
};
// Exact repeated rail, two reliable shoulders and one withheld observation on each side.
std::optional<Curve> fit(const AudioBuffer&,Peak);
std::vector<Peak> detect(const AudioBuffer&);
}
