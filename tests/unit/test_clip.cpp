#include <algorithm>
#include <cmath>
#include "tests/TestHarness.h"
#include "core/continuum/Survey.h"
#include <limits>
using namespace cw;
TEST(clip_boundaries_both_polarities_and_lengths){
    for(int rate:{44100,48000,88200,96000,176400,192000})for(int n=2;n<=12;n++){
        AudioBuffer x(2,64,rate);
        for(int c=0;c<2;c++)for(int i=17;i<=22+n;i++){
            double t=i-19;
            x.channel(c)[i]=(c?-1.:1.)*std::min(1.,.999+.0015*t*(n+1-t));
        }
        auto peaks=clip::detect(x);
        CHECK(peaks.size()==2);
        for(auto p:peaks){
            auto fit=clip::fit(x,p);
            CHECK(bool(fit));
            if(fit)for(int j=1;j<=n;j++)CHECK_NEAR(fit->at(j),(p.channel?-1.:1.)*(.999+.0015*j*(n+1-j)),1e-12);
        }
        CHECK(!clip::fit(x,{0,SIZE_MAX,5}));
        CHECK(!clip::fit(x,{1,0,2}));
        CHECK(!clip::fit(x,{1,20,13}));
        x.channel(0)[17]=.01;
        CHECK(clip::detect(x).size()==1);
    }
}
TEST(clip_continuum_approval_and_residual){
    AudioBuffer x(1,48000,48000),y;
    auto& v=x.channel(0);
    for(int i=0;i<48000;i++)v[i]=.3;
    for(int i=-6;i<=6;i++)v[12000+i]=std::min(1.,1.04-.006*i*i);
    omega::Control ctl;
    auto s=omega::scan(x,"fixture",ctl);
    CHECK(s.peaks.size()==1);
    CHECK(s.available&omega::Clip);
    residual::Ledger ledger;
    omega::restore(x,s,0,clean::Preset::GentleClean,y,ctl);
    CHECK(v==y.channel(0));
    omega::restore(x,s,omega::Clip,clean::Preset::GentleClean,y,ctl,&ledger);
    for(int i=0;i<48000;i++){
        int j=i-12000;
        if(std::abs(j)<=2){CHECK_NEAR(y.channel(0)[i],1.04-.006*j*j,1e-12);}
        else if(y.channel(0)[i]!=v[i]){CHECK(false);break;}
    }
    CHECK_NEAR(ledger.audio[5][12000],.04,1e-7);
    CHECK(ledger.maxError<1e-7);
}
TEST(extended_clip_explicit_approval_both_channels_and_boundary){
    AudioBuffer x(2,48000,48000),out;
    for(int c=0;c<2;++c)for(int j=-10;j<=10;++j){
        x.channel(c)[24000+j]=(c?-1.:1.)*std::min(1.,1.12-.002*j*j);
    }
    omega::Control ctl;
    auto plan=omega::scan(x,"fixture",ctl);
    CHECK(plan.peaks.empty());
    CHECK(plan.extension.extra.size()==2);
    CHECK(plan.available&omega::Extended);
    residual::Ledger parts;
    omega::restore(x,plan,0,clean::Preset::GentleClean,out,ctl);
    CHECK(out.channel(0)==x.channel(0));
    omega::restore(x,plan,omega::Extended,clean::Preset::GentleClean,out,ctl,&parts);
    for(int c=0;c<2;c++)for(int j=-10;j<=10;++j){
        CHECK_NEAR(out.channel(c)[24000+j],(c?-1.:1.)*(1.12-.002*j*j),1e-12);
    }
    CHECK_NEAR(parts.audio[6][48001],-.12,1e-7);
    CHECK(parts.audio[5].empty());
    CHECK(!clip::curvature(x,{0,0,3}).ok());
    CHECK(!clip::curvature(x,{0,SIZE_MAX,3}).ok());
    CHECK(!clip::curvature(x,{0,23993,25}).ok());
    CHECK(!clip::curvature(x,{2,23993,15}).ok());
    x.channel(0)[24000]=.999;
    CHECK(!clip::curvature(x,{0,23993,15}).ok());
}

TEST(sparse_peak_locality_consistency_and_cancellation){
    for(auto center:{24,128,493}){
        AudioBuffer x(2,512,48000);
        for(int c=0;c<2;c++)for(int j=0;j<512;j++)
            x.channel(c)[j]=(c?-1.:1.)*std::clamp(1.24*std::cos(.045*(j-center)),-1.,1.);
        auto peaks=clip::sparseRuns(x);
        CHECK(!peaks.empty());
        auto y=x;
        auto stats=clip::sparse(x,peaks,y,false);
        CHECK(stats.changed>0);
        CHECK(stats.windows>0&&stats.iterations<=24*stats.windows);
        auto again=x;
        clip::sparse(x,peaks,again,false);
        for(int c=0;c<2;c++){
            CHECK(y.channel(c)==again.channel(c));
            for(int j=0;j<512;j++){
                double a=x.channel(c)[j],b=y.channel(c)[j];
                if(a==b)continue;
                CHECK(std::abs(a)==1.&&a*b>=1.&&std::abs(b)<=1.25000001);
                bool inside=false;
                for(auto p:peaks)if(c==p.channel&&size_t(j)>=p.start&&size_t(j)<p.start+p.length)inside=true;
                CHECK(inside);
            }
        }
        bool cancelled=false;
        try{clip::sparse(x,peaks,again,true);}catch(const std::runtime_error&){cancelled=true;}
        CHECK(cancelled);
    }
}
