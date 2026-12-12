#pragma once
#include "core/analysis/Motion.h"
#include "core/analysis/AirEvidence.h"
#include "engines/clip/Sparse.h"
#include "engines/clip/Curvature.h"
#include "core/analysis/SongAnalyzer.h"
#include "engines/clean/AutoChain.h"
#include <atomic>
#include "core/residual/Ledger.h"
namespace cw::omega {
enum Work : unsigned { Haze=1, Ess=2, Ring=4, Impulse=8, Gap=16, Clip=32, Extended=64, Sparse=128 };
struct Cell {
    size_t start=0;
    double high=0, flat=0, prominence=0, correlation=0;
    air::Evidence air;
    motion::Result motion;
    int diffuseFrames=0, highFrames=0;
    unsigned flags=0;
    double bands[16]{};
};
struct Survey {
    AnalysisReport facts;
    std::vector<Cell> map;
    std::vector<DetectedEvent> gaps;
    std::vector<clip::Peak> peaks;
    clip::Audit extension;
    std::vector<clip::Peak> sparsePeaks;
    size_t steadyCount=0,floorCount=0,assessed=0;
    unsigned available=0;
    size_t hop=0;
    std::string json() const;
};
struct Control { std::atomic<bool> stop{false}; std::atomic<int> percent{0}; };
Survey scan(const AudioBuffer&,const std::string&,Control&);
std::string explain(const Survey&,std::string);
clean::ChainReport restore(const AudioBuffer&,const Survey&,unsigned,clean::Preset,AudioBuffer&,Control&,residual::Ledger* ledger=nullptr);
}
