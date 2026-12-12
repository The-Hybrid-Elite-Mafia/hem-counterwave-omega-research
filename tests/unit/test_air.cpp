#include "core/continuum/Survey.h"
#include "tests/TestHarness.h"
#include <cmath>
using namespace cw;
TEST(air_excludes_bursts_tones_and_silence){
    std::vector<double> p(513);
    auto none=air::observe(p,48000,1024);
    CHECK(!air::summarize(std::vector<air::Frame>(200,none)).review);
    p[180]=1;
    auto tone=air::observe(p,48000,1024);
    CHECK(!air::summarize(std::vector<air::Frame>(200,tone)).review);
    for(auto& v:p)v=1;
    auto noise=air::observe(p,48000,1024);
    std::vector<air::Frame> frames(200,noise);
    auto e=air::summarize(frames);
    CHECK(e.review);
    CHECK_NEAR(e.bands[0].floor,10*std::log10(172./(.375*1024*1024)),1e-10);
    for(int i=0;i<100;i++)frames[i]=none;
    CHECK(!air::summarize(frames).review);
}
TEST(air_insufficient_context){
    omega::Control c;
    for(int rate:{32000,44100,48000,88200,96000,176400,192000}){
        AudioBuffer b(1,size_t(rate*2+1),rate);
        auto q=omega::scan(b,"",c);
        CHECK(q.assessed==(rate>=36000?8u:0u));
        CHECK(q.steadyCount==0);
        CHECK(q.map.back().air.frames==0);
        CHECK(q.available==0);
    }
}
TEST(air_floor_beneath_bursts){
    std::vector<air::Frame> frames(200,air::observe(std::vector<double>(513,1),48000,1024));
    for(int i=160;i<200;++i) for(auto& b:frames[i]) b.level+=14;
    auto e=air::summarize(frames);
    CHECK(!e.review && e.underBursts);
    for(auto& f:frames) for(auto& b:f) b.level-=60;
    CHECK(!air::summarize(frames).underBursts);
}
