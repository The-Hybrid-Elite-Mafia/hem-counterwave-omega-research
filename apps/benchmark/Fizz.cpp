#include "engines/fizz/Fizz.h"
#include "core/audio/WavFile.h"
#include <filesystem>
#include <iostream>
int main(int argc,char** argv)try{
    if(argc!=4||std::string(argv[1])!="--render-fixture")
        throw std::runtime_error("cw_fizz --render-fixture input.wav NEW_DIRECTORY (48 kHz, <=10 s, float32 output)");
    auto wav=cw::readWav(argv[2]);
    if(!wav||wav->nonFiniteSamples)throw std::runtime_error("Invalid WAV");
    std::filesystem::path out(argv[3]);
    if(!std::filesystem::create_directory(out))throw std::runtime_error("Choose a new directory");
    for(auto m:{cw::fizz::Method::Power,cw::fizz::Method::Local}){
        auto y=cw::fizz::candidate(wav->audio,m,1);
        auto r=cw::writeWav((out/(m==cw::fizz::Method::Power?"power.wav":"local.wav")).string(),y,{cw::SampleFormat::Float32});
        if(!r||r->nonFiniteSamples)throw std::runtime_error("Export failed");
    }
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
