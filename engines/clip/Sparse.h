#pragma once
#include "engines/clip/Clip.h"
#include <atomic>
namespace cw::clip {
struct SparseStats { size_t windows=0, rejected=0, changed=0, iterations=0; };
std::vector<Peak> sparseRuns(const AudioBuffer& x);
SparseStats sparse(const AudioBuffer& x,const std::vector<Peak>& peaks,AudioBuffer& y,const std::atomic<bool>& stop);
}
