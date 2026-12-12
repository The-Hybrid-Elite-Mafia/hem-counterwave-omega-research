#include "engines/fizz/Fizz.h"
#include "tests/TestHarness.h"
#include <random>
using namespace cw;
TEST(fizz_controls){
    AudioBuffer x(2,24000,48000);
    std::mt19937 rng(123);
    for(size_t i=0;i<x.frames();++i)x.channel(1)[i]=x.channel(0)[i]=std::uniform_real_distribution<double>(-.03,.03)(rng);
    for(auto m:{fizz::Method::Power,fizz::Method::Local}){
        CHECK(fizz::candidate(x,m,0).channel(0)==x.channel(0));
        auto y=fizz::candidate(x,m,1);
        CHECK(y.channel(0)==y.channel(1));
        CHECK(y.channel(0)!=x.channel(0));
        bool rejected=false;
        try{fizz::candidate(x,m,1.01);}catch(const std::invalid_argument&){rejected=true;}
        CHECK(rejected);
        x.channel(1).assign(x.frames(),0.);
        CHECK(fizz::candidate(x,m,1).channel(0)==x.channel(0));
        x.channel(1)=x.channel(0);
    }
}
