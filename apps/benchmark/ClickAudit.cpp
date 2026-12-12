#include "core/lab/DegradationLab.h"
#include "core/continuum/Survey.h"
#include <algorithm>
#include <iostream>
int main(){
    using namespace cw;
    std::cout<<"fixture,injected,detected,false_events,near_note_change,shares_analysis_window,unchanged_fixture_overlap,edited_in_mask,edited_outside,worse\n";
    for(auto m:{lab::Material::HarmonicVoice,lab::Material::PluckedString,lab::Material::HiHats,lab::Material::Mix}){
        auto clean=lab::makeCleanStereo(m,44100,10,2026),dirty=clean;
        auto truth=lab::injectClicks(dirty,lab::ClickSpec{},77);
        omega::Control ctl;
        auto base=omega::scan(clean,"",ctl),s=omega::scan(dirty,"",ctl);
        std::vector<std::pair<int,std::pair<size_t,size_t>>> hits;
        size_t near=0,repeat=0,shared=0;
        for(auto& e:s.facts.clicks.events)if(isRepairable(e)){
            hits.push_back({e.channel,{e.start,e.length}});
            bool match=false;
            for(auto& d:truth)if(d.channel==e.channel&&d.start<e.start+e.length&&e.start<d.start+d.length)match=true;
            if(match)continue;
            // 46 ms block at 44.1 kHz, margin p + guard + width = 156.
            size_t block=e.start/2029*2029;
            for(auto& d:truth)if(d.channel==e.channel&&d.start<block+2029+156&&d.start+d.length+156>block){shared++;break;}
            if(m==lab::Material::HarmonicVoice&&std::min(e.start%26460,26460-e.start%26460)<100)near++;
            for(auto& d:base.facts.clicks.events)
                if(isRepairable(d)&&d.channel==e.channel&&d.start<e.start+e.length&&e.start<d.start+d.length){repeat++;break;}
        }
        AudioBuffer out;
        omega::restore(dirty,s,s.available&omega::Impulse,clean::Preset::GentleClean,out,ctl);
        auto report=lab::scoreRestoration(lab::toString(m),clean,dirty,out,truth,hits);
        size_t edited=0,outside=0,worse=0;
        for(int c=0;c<2;c++)for(size_t i=0;i<out.frames();i++){
            double v=clean.channel(c)[i],x=dirty.channel(c)[i],y=out.channel(c)[i];
            if(y==x)continue;
            if(x==v)outside++;else edited++;
            worse+=std::abs(y-v)>std::abs(x-v);
        }
        std::cout<<lab::toString(m)<<","<<truth.size()<<","<<report.detected<<","<<report.falseAlarmEvents<<","<<near<<","<<shared<<","<<repeat<<","<<edited<<","<<outside<<","<<worse<<"\n";
    }
}
