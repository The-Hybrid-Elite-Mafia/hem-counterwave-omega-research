#include "core/analysis/Motion.h"
#include "tests/TestHarness.h"
using namespace cw;
TEST(motion_guard){
    motion::Tracker t;
    for(int i=0;i<24;i++){
        std::vector<double> p(513);
        p[10]=500;p[20]=100;p[160+i%8]=10;
        t.observe(p,48000);
    }
    CHECK(!t.finish(0).moving);
    CHECK(!t.finish(0).drift);
    t={};
    for(int i=0;i<24;i++){
        std::vector<double> p(513);
        p[10]=500;p[20]=100;p[160+i]=10;
        t.observe(p,48000);
    }
    auto m=t.finish(1);
    CHECK(m.moving&&m.drift&&m.paired==24&&m.channel==1);
    CHECK_NEAR(m.excursionHz,843.75,1e-6);
}
