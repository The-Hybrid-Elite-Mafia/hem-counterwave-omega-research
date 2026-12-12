#include "core/continuum/Survey.h"
#include "engines/declick/DeclickEngine.h"
#include "engines/gap/Gap.h"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace cw::omega {
clean::ChainReport restore(const AudioBuffer& x,const Survey& s,unsigned approval,clean::Preset preset,AudioBuffer& y,Control& ctl,residual::Ledger* ledger){
    if(&x==&y||s.map.empty()||!s.hop||s.facts.sampleRate!=x.sampleRate()||s.facts.channels!=x.channels()||
       s.map.size()!=(x.frames()+s.hop-1)/s.hop||(approval&~s.available))throw std::invalid_argument("Mismatched plan");
    auto cfg=clean::presetSettings(preset);
    clean::ChainReport rep;
    rep.preset=cfg.presetName;
    rep.requestedStrength=approval?cfg.strength:0;
    y=x;
    auto cancelled=[&]{if(ctl.stop)throw std::runtime_error("Cancelled. Original retained.");};
    cancelled();
    if(ledger)ledger->reset(x,approval);
    size_t fixed=0;
    if(approval&Gap) for(auto& g:s.gaps){cancelled();
        if(gap::fill(x,g,y)){
            ++fixed;
            if(ledger)for(size_t i=g.start;i<g.start+g.length;++i)
                ledger->add(4,i*size_t(x.channels())+size_t(g.channel),y.channel(g.channel)[i]-x.channel(g.channel)[i]);
        }
    }
    rep.stages.push_back({16,"Short gap / C",approval&Gap?"evaluated":"bypassed",{{"filled",double(fixed)}}});
    if(approval&Clip){
        size_t rebuilt=0;
        for(auto p:s.peaks){
            cancelled();
            auto curve=clip::fit(x,p);
            if(!curve)continue;
            const auto& v=x.channel(p.channel);
            auto& dest=y.channel(p.channel);
            if(!std::equal(v.begin()+p.start-3,v.begin()+p.start+p.length+3,dest.begin()+p.start-3))continue;
            for(size_t j=0;j<p.length;++j){
                size_t i=p.start+j;
                dest[i]=curve->at(double(j+1));
                if(ledger)ledger->add(5,i*size_t(x.channels())+size_t(p.channel),dest[i]-v[i]);
            }
            ++rebuilt;
        }
        rep.stages.push_back({7,"Clip Rebuild / C / quadratic v1","evaluated",{{"eligible",double(s.peaks.size())},{"rebuilt",double(rebuilt)}}});
        rep.notes.push_back("Estimated peaks can exceed 0 dBFS. Use float audio and reduce monitor level.");
    }
    if(approval&Extended){
        size_t rebuilt=0;
        for(auto p:s.extension.extra){
            cancelled();
            auto candidate=clip::curvature(x,p);
            if(!candidate.ok()||p.length<2||clip::fit(x,p))continue;
            auto& dest=y.channel(p.channel);
            const auto& v=x.channel(p.channel);
            if(!std::equal(v.begin()+p.start-2,v.begin()+p.start+p.length+2,dest.begin()+p.start-2))continue;
            for(size_t j=0;j<p.length;j++){
                auto i=p.start+j;
                dest[i]=candidate.values[j];
                if(ledger)ledger->add(6,i*size_t(x.channels())+size_t(p.channel),dest[i]-v[i]);
            }
            ++rebuilt;
        }
        rep.stages.push_back({7,"Extended peaks / C / curvature v1","evaluated",{{"eligible",double(s.extension.extra.size())},{"rebuilt",double(rebuilt)}}});
        rep.notes.push_back("Extra peaks estimated from four neighbors. Float peaks may exceed 0 dBFS.");
    }
    if(approval&Sparse){
        auto stats=clip::sparse(x,s.sparsePeaks,y,ctl.stop);
        if(ledger)for(auto p:s.sparsePeaks)
            for(size_t j=p.start;j<p.start+p.length;j++)
                ledger->add(7,j*size_t(x.channels())+size_t(p.channel),y.channel(p.channel)[j]-x.channel(p.channel)[j]);
        rep.stages.push_back({7,"Sparse peaks / C / analysis v1","evaluated",
            {{"eligible",double(s.sparsePeaks.size())},{"windows",double(stats.windows)},{"iterations",double(stats.iterations)},
             {"rejected",double(stats.rejected)},{"changed_samples",double(stats.changed)}}});
        rep.notes.push_back("Sparse estimates may exceed 0 dBFS and alter intentional distortion.");
    }
    if(approval&Impulse){
        declick::DeclickEngine eng;
        if(!eng.configure(x.sampleRate(),x.channels())||!eng.setParameter("strength",100))throw std::runtime_error("Invalid click settings");
        eng.setBypassed(false);
        DetectionResult d;
        for(auto& e:s.facts.clicks.events)if(isRepairable(e)&&e.peakScore>=cfg.declickK){
            bool conflict=false;
            for(auto& g:s.gaps)if(g.channel==e.channel&&g.start<e.start+e.length+64&&e.start<g.start+g.length+64){conflict=true;break;}
            if(approval&Clip){
                auto it=std::lower_bound(s.peaks.begin(),s.peaks.end(),std::pair{e.channel,e.start>16?e.start-16:0},
                    [](auto p,auto key){return std::pair{p.channel,p.start}<key;});
                if(it!=s.peaks.end()&&it->channel==e.channel&&it->start<e.start+e.length+3)conflict=true;
            }
            if(approval&Extended){
                auto& peaks=s.extension.extra;
                auto it=std::lower_bound(peaks.begin(),peaks.end(),std::pair{e.channel,e.start>27?e.start-27:0},
                    [](auto p,auto key){return std::pair{p.channel,p.start}<key;});
                if(it!=peaks.end()&&it->channel==e.channel&&it->start<e.start+e.length+2)conflict=true;
            }
            if(approval&Sparse){
                const auto& peaks=s.sparsePeaks;
                auto it=std::lower_bound(peaks.begin(),peaks.end(),std::pair{e.channel,e.start>51?e.start-51:0},
                    [](auto p,auto key){return std::pair{p.channel,p.start}<key;});
                if(it!=peaks.end()&&it->channel==e.channel&&it->start<e.start+e.length+2)conflict=true;
            }
            if(conflict)continue;
            // Restrict isolated bipolar derivative pairs to their center.
            // If no isolated excursion dominates, abstain on this event.
            const auto& v=x.channel(e.channel);
            size_t best=0;
            double score=0;
            for(size_t i=std::max<size_t>(2,e.start);i<e.start+e.length && i+2<v.size();++i){
                double l=v[i]-v[i-1],r=v[i]-v[i+1];
                double local=std::max({1e-5,std::abs(v[i-1]-v[i-2]),std::abs(v[i+1]-v[i+2]),.5*std::abs(v[i+1]-v[i-1])});
                double q=std::min(std::abs(l),std::abs(r))/local;
                if(l*r>0&&q>8&&q>score){best=i;score=q;}
            }
            if(best){auto event=e;event.start=best;event.length=1;d.events.push_back(event);}
        }
        AudioBuffer z;
        auto pr=eng.process(x,d,z);
        if(!pr)throw std::runtime_error(pr.error());
        for(int c=0;c<x.channels();++c)for(size_t i=0;i<x.frames();++i)
            if(z.channel(c)[i]!=x.channel(c)[i]&&y.channel(c)[i]==x.channel(c)[i]){
                y.channel(c)[i]=z.channel(c)[i];
                if(ledger)ledger->add(3,i*size_t(x.channels())+size_t(c),z.channel(c)[i]-x.channel(c)[i]);
            }
        rep.stages.push_back({1,"Impulse / C","evaluated",{{"events",double(pr->eventsRepaired)},{"minimum_score",cfg.declickK}}});
    }
    const size_t stride=s.hop*16,fade=s.hop;
    const auto base=y;
    cfg.enableStage[5]=false;
    for(size_t a=0;a<x.frames();a+=stride){
        cancelled();
        size_t end=std::min(x.frames(),a+stride+fade);
        unsigned bits=0;
        for(size_t i=a;i<end;i+=s.hop)bits|=s.map[i/s.hop].flags;
        bits&=approval&7;
        ctl.percent=int(100*a/x.frames());
        if(!bits)continue;
        size_t lo=a? a-fade:0,hi=std::min(x.frames(),end+fade);
        AudioBuffer tile(x.channels(),hi-lo,x.sampleRate()),z;
        for(int c=0;c<x.channels();++c)std::copy_n(base.data(c)+lo,hi-lo,tile.data(c));
        for(int k=0;k<3;++k)cfg.enableStage[2+k]=bool(bits&(1u<<k));
        clean::SpectralChanges changes;
        auto r=clean::runAutoChain(tile,cfg,z,ledger?&changes:nullptr);
        if(!r)throw std::runtime_error(r.error());
        rep.backoffSteps+=r->backoffSteps;
        rep.checks.insert(rep.checks.end(),r->checks.begin(),r->checks.end());
        rep.usedStrength=std::max(rep.usedStrength,r->usedStrength);
        for(int k=0;k<3;++k)rep.stageStrength[k]=std::max(rep.stageStrength[k],r->stageStrength[k]);
        rep.stages.push_back({27,"Adaptive spectrum / B","evaluated",{{"first",double(a)},{"end",double(end)},{"bits",double(bits)},{"haze",r->stageStrength[0]},{"ess",r->stageStrength[1]},{"ring",r->stageStrength[2]}}});
        for(size_t i=a;i<end;++i){
            double w=1;
            if(a&&i<a+fade)w=.5-.5*std::cos(std::numbers::pi*double(i-a)/double(fade));
            if(i>=a+stride)w=.5+.5*std::cos(std::numbers::pi*double(i-a-stride)/double(fade));
            for(int c=0;c<x.channels();++c){
                y.channel(c)[i]+=w*(z.channel(c)[i-lo]-tile.channel(c)[i-lo]);
                if(ledger)for(int k=0;k<3;++k)if(changes[k].frames())
                    ledger->add(k,i*size_t(x.channels())+size_t(c),w*changes[k].channel(c)[i-lo]);
            }
        }
    }
    double energy=0,diff=0,pk=0;
    for(int c=0;c<x.channels();++c)for(size_t i=0;i<x.frames();++i){
        double v=y.channel(c)[i],u=x.channel(c)[i];
        if(!std::isfinite(v))throw std::runtime_error("Non-finite candidate rejected");
        energy+=u*u;diff+=(v-u)*(v-u);pk=std::max(pk,std::abs(v));
    }
    if(diff>.04*energy)throw std::runtime_error("Total correction exceeded experimental energy budget. Try fewer stages.");
    rep.outputPeakDbfs=20*std::log10(std::max(pk,1e-20));
    rep.notes.push_back("Experimental. No mastering or neural generation. Approved bits "+std::to_string(approval)+". Difference includes musical changes.");
    rep.notes.push_back("Correction energy / source energy = "+std::to_string(diff/std::max(energy,1e-30)));
    if(ledger){
        ledger->verify(x,y);
        rep.stages.push_back({25,"Engine sum versus float render","verified",{{"maximum_absolute_error",ledger->maxError}}});
    }
    ctl.percent=100;
    return rep;
}
}
