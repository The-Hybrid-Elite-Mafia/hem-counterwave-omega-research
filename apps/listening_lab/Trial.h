#pragma once
#include <random>
#include <string>
namespace cw::listening {
class Trial {
    std::mt19937 gen;
    bool xIsB=false;
    bool heard[3]{};
public:
    int count=0,correct=0;
    std::string csv="trial,x,answer,correct\n";
    explicit Trial(unsigned seed):gen(seed){next();}
    void next(){xIsB=bool(gen()&1u);for(auto& h:heard)h=false;}
    bool play(int i){if(i<0||i>2)return false;heard[i]=true;return i==2?xIsB:i==1;}
    bool ready()const{return heard[0]&&heard[1]&&heard[2];}
    void answer(bool b){
        if(!ready())return;
        ++count;correct+=b==xIsB;
        csv+=std::to_string(count)+(xIsB?",B":",A")+(b?",B":",A")+(b==xIsB?",1\n":",0\n");
        next();
    }
};
}
