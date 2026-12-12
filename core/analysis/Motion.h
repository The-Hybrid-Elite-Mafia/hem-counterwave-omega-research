#pragma once
#include <vector>
namespace cw::motion {
struct Result {
    int frames=0, tracked=0, paired=0, channel=0;
    double lowHz=0, highHz=0, excursionHz=0, relativeCents=0;
    bool moving=false, drift=false;
};
struct Tracker {
    double last=0;
    std::vector<double> highs, ratios;
    double low=0;
    void observe(const std::vector<double>& power,double rate);
    Result finish(int channel) const;
    int frames=0;
};
}
