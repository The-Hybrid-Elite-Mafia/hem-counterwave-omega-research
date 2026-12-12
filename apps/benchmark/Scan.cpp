#include "core/continuum/Survey.h"
#include "core/audio/WavFile.h"
#include "core/project/Sha256.h"
#include <iostream>
int main(int argc,char** argv)try{
    if(argc!=2)throw std::runtime_error("Usage: cw_scan input.wav");
    auto bytes=cw::readFileBytes(argv[1]);
    if(!bytes)throw std::runtime_error(bytes.error());
    auto wav=cw::parseWav(*bytes);
    if(!wav||wav->nonFiniteSamples)throw std::runtime_error("Unsupported or non-finite input");
    cw::omega::Control control;
    std::cout<<cw::omega::scan(wav->audio,cw::Sha256::hex(*bytes),control).json()<<'\n';
    return std::cout?0:1;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
