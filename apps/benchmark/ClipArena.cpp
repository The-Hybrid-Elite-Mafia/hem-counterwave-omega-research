#include "core/audio/WavFile.h"
#include "engines/clean/CleanStages.h"
#include "engines/clip/Clip.h"
#include <iomanip>
#include <iostream>
#include <cmath>

int main(int argc,char** argv) try {
    using namespace cw;
    if(argc!=3)throw std::runtime_error("cw_clip_arena reference.wav clipped.wav");
    auto read=[](const char* path){
        auto data=readFileBytes(path);
        if(!data)throw std::runtime_error(data.error());
        auto wav=parseWav(*data);
        if(!wav||wav->nonFiniteSamples)throw std::runtime_error("Invalid WAV");
        return std::move(wav->audio);
    };
    auto ref=read(argv[1]),x=read(argv[2]);
    if(!x.frames()||!ref.sameShape(x)||ref.sampleRate()!=x.sampleRate())throw std::runtime_error("Alignment mismatch");
    auto report=[&](const char* name,const AudioBuffer& y){
        double error=0;
        size_t changed=0,outside=0,worse=0;
        for(int c=0;c<x.channels();c++)for(size_t i=0;i<x.frames();i++){
            double a=ref.channel(c)[i],b=x.channel(c)[i],z=double(float(y.channel(c)[i]));
            if(!std::isfinite(z))throw std::runtime_error("Nonfinite estimate");
            error+=(z-a)*(z-a);
            changed+=z!=b;
            outside+=a==b&&z!=b;
            worse+=std::abs(z-a)>std::abs(b-a);
        }
        std::cout<<name<<","<<changed<<","<<outside<<","<<worse<<","<<std::setprecision(14)<<error/double(x.frames())/x.channels()<<"\n";
    };
    report("input",x);
    auto y=x;
    for(auto p:clip::detect(x)){
        auto q=clip::fit(x,p).value();
        for(size_t j=0;j<p.length;++j)y.channel(p.channel)[p.start+j]=q.at(double(j+1));
    }
    report("quadratic",y);
    y=x;
    for(int c=0;c<x.channels();++c)clean::declipRuns(y.channel(c),12,1.);
    report("legacy_lsar",y);
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
