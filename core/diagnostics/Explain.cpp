#include "core/continuum/Survey.h"
#include <algorithm>
#include <cctype>
#include <sstream>
namespace cw::omega {
std::string explain(const Survey& s,std::string q){
    for(char& c:q)c=char(std::tolower(static_cast<unsigned char>(c)));
    auto has=[&](const char* t){return q.find(t)!=std::string::npos;};
    std::ostringstream o;
    size_t bright=0,negative=0,clip=0,ring=0;
    for(auto& m:s.map){ bright+=bool(m.flags&Haze);negative+=m.correlation<0;ring+=bool(m.flags&Ring); }
    for(auto& c:s.facts.channelStats)clip+=c.fullScaleRuns;
    if(has("stereo")||has("phase")) {
        if(s.facts.channels==1)o<<"Mono source. Stereo comparison unavailable.";
        else o<<negative<<" windows have negative channel correlation. This can be intentional width. No alignment change proposed.";
    } else if(has("bass")||has("distort")||has("clip"))
        o<<clip<<" full-scale runs of 3 or more samples. Source uncertain. "<<s.peaks.size()<<" conservative candidates and "<<s.extension.extra.size()<<" extra estimates plus "<<s.sparsePeaks.size()<<" sparse candidates. Intentional distortion may be affected.";
    else if(has("click")||has("pop"))
        o<<((s.available&Impulse)?"Strong click candidates found. Review attacks before approving.":"No strong click candidate. Leave attacks intact.")<<" Short zero runs: "<<s.gaps.size()<<".";
    else if(has("lost")||has("underwater")||has("voice")||has("natural"))
        o<<"Estimated bandwidth "<<int(s.facts.spectrum.bandwidthHz)<<" Hz. Cannot establish missing content or vocal identity. No synthesis.";
    else if(has("hiss")||has("static")||has("noise")||has("metal")||has("ring")||has("cymbal")||has("air")||has("fizz")||has("vocal"))
        o<<bright<<" broad high-frequency windows, "<<ring<<" with prominent peaks out of "<<s.map.size()<<". Cymbals, consonants and harmonics can trigger these. Audition changes for dullness.";
    else o<<"Review the scan below. The cause is uncertain. Leave any doubtful repair unchecked.";
    if(s.assessed)o<<" Steady high bands in "<<s.steadyCount<<" of "<<s.assessed<<" windows. "<<s.floorCount<<" more with a stable floor under changing highs. Use AIR to review. Texture alone cannot confirm noise.";
    return o.str();
}
}
