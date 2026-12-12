#pragma once
#include "core/engine/Engine.h"
namespace cw::gap {
std::vector<DetectedEvent> detect(const AudioBuffer&);
bool fill(const AudioBuffer&,const DetectedEvent&,AudioBuffer&);
}
