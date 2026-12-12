#include "core/continuum/Survey.h"
#include "core/project/Sha256.h"
#include "core/audio/WavFile.h"
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char** argv) try{
    using namespace cw;
    if(argc!=4)throw std::runtime_error("cw_trial source.wav freshPrefix approvedBits");
    auto bytes=readFileBytes(argv[1]);
    if(!bytes)throw std::runtime_error(bytes.error());
    auto wav=parseWav(*bytes);
    if(!wav||wav->nonFiniteSamples)throw std::runtime_error("Invalid WAV");
    auto& x=wav->audio;
    omega::Control ctrl;
    auto plan=omega::scan(x,Sha256::hex(*bytes),ctrl);
    std::string base=argv[2],arg=argv[3];
    if(arg.empty()||arg.size()>3||arg.find_first_not_of("0123456789")!=std::string::npos||std::stoul(arg)>255)
        throw std::runtime_error("Expected bit mask 0-255");
    auto bits=unsigned(std::stoul(arg))&plan.available;
    auto save=[&](std::string name,const std::string& data){
        std::ofstream f(base+name,std::ios::noreplace);
        f<<data;f.close();if(!f)throw std::runtime_error("Cannot create "+base+name);
    };
    save("_scan.json",plan.json());
    AudioBuffer y;
    residual::Ledger ledger;
    auto r=omega::restore(x,plan,bits,clean::Preset::GentleClean,y,ctrl,&ledger);
    save("_report.json",clean::toJson(r));
    auto write=[&](std::string suffix){
        EncodeReport report;
        auto v=buildWavFile(y,{SampleFormat::Float32},report);
        std::ofstream file(base+suffix+".wav",std::ios::binary|std::ios::noreplace);
        file.write(reinterpret_cast<const char*>(v.data()),std::streamsize(v.size()));file.close();
        if(!file)throw std::runtime_error("Cannot create WAV");
    };
    write("");
    for(int c=0;c<x.channels();++c)for(size_t i=0;i<x.frames();++i)y.channel(c)[i]=x.channel(c)[i]-double(float(y.channel(c)[i]));
    write("_difference");
    for(int c=0;c<x.channels();++c)for(auto& v:y.channel(c))v=-v;
    write("_added");
    for(int k=0;k<residual::count;++k)if(!ledger.audio[k].empty()){
        for(int c=0;c<x.channels();++c)for(size_t i=0;i<x.frames();++i)
            y.channel(c)[i]=ledger.audio[k][i*size_t(x.channels())+size_t(c)];
        write(std::string("_")+residual::tags[k]);
    }
    std::cout<<clean::toPlainText(r);
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
