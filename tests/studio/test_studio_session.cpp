// Phase U: studio session model (background Gentle/Deep renders, overviews, export) on synthetic ground truth.
#include "apps/studio/Media.h"
#include "apps/studio/StudioSession.h"
#include "core/lab/DegradationLab.h"
#include "core/lab/SpectralDefects.h"
#include "tests/TestHarness.h"

#include <cmath>
#include <algorithm>
#include <filesystem>
#include <thread>

using namespace cw;
using namespace cw::studio;

namespace {
constexpr double kFs = 48000.0;

AudioBuffer dirtySong(double seconds) {
    auto clean = lab::makeCleanStereo(lab::Material::Mix, kFs, seconds, 77);
    auto dirty = clean;
    lab::addInto(dirty, lab::makeHaze(clean, -30.0, 5));
    lab::addInto(dirty, lab::makeShimmer(clean, -28.0, 6));
    return dirty;
}

std::filesystem::path tempDir(const char* name) {
    auto d = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove_all(d);
    std::filesystem::create_directories(d);
    return d;
}
} // namespace

TEST(session_overview_matches_brute_force) {
    Track t;
    t.channels = 2;
    t.sampleRate = kFs;
    t.frames = 10000;
    t.interleaved.resize(20000);
    for (std::size_t i = 0; i < 20000; ++i) t.interleaved[i] = static_cast<float>(std::sin(0.37 * double(i)) * (1.0 + double(i % 97) / 97.0) * 0.4);
    auto ov = buildOverview(t, 256);
    CHECK(ov.mn.size() == (10000 + 255) / 256);
    std::size_t bad = 0;
    for (std::size_t b = 0; b < ov.mn.size(); ++b) {
        float lo = 1e9f, hi = -1e9f;
        for (std::size_t f = b * 256; f < std::min<std::size_t>(10000, (b + 1) * 256); ++f)
            for (int c = 0; c < 2; ++c) { lo = std::min(lo, t.sample(f, c)); hi = std::max(hi, t.sample(f, c)); }
        bad += (lo != ov.mn[b]) || (hi != ov.mx[b]);
    }
    CHECK(bad == 0);
    // zoomed-in column (fewer frames than a bucket) reads raw samples
    auto p = overviewRange(ov, 1000, 1010, &t);
    float lo = 1e9f, hi = -1e9f;
    for (std::size_t f = 1000; f < 1010; ++f)
        for (int c = 0; c < 2; ++c) { lo = std::min(lo, t.sample(f, c)); hi = std::max(hi, t.sample(f, c)); }
    CHECK(p.mn == lo && p.mx == hi);
    // difference overview of a track with itself is silent
    auto z = buildDifferenceOverview(t, t, 256);
    CHECK(std::all_of(z.mx.begin(), z.mx.end(), [](float v) { return v == 0.f; }));
}

TEST(session_renders_both_presets_in_background_and_publishes) {
    PlaybackEngine e;
    StudioSession s(e);
    auto song = dirtySong(4.0);
    const auto input = song;
    s.openBuffer(std::move(song), "/tmp/synthetic_song.wav", "WAV FLOAT32", true);
    CHECK(s.song().loaded && s.song().channels == 2);
    CHECK_NEAR(s.song().durationSeconds, 4.0, 1e-9);
    CHECK(e.sourceAvailable(Source::Before));
    CHECK(!e.sourceAvailable(Source::Gentle));

    // playback runs while the renders happen
    e.play();
    std::vector<float> buf(512 * 2);
    s.startRender(clean::Preset::GentleClean);
    s.startRender(clean::Preset::DeepClean);
    CHECK(s.render(clean::Preset::GentleClean).state == RenderState::Running);
    CHECK(s.render(clean::Preset::DeepClean).state == RenderState::Queued); // one render at a time (memory)
    for (int k = 0; k < 20; ++k) e.render(buf.data(), 512, 2);
    const bool finished = s.waitForRenders(300.0);
    CHECK(finished);
    for (auto p : {clean::Preset::GentleClean, clean::Preset::DeepClean}) {
        const auto v = s.render(p);
        INFO("%s: %s in %.2f s, removed %.1f dB re song, out peak %.2f dBFS, back-off %d, difference check %s",
             p == clean::Preset::GentleClean ? "Gentle" : "Deep", v.state == RenderState::Ready ? "ready" : v.error.c_str(),
             v.elapsedSeconds, v.removedRmsDb, v.outputPeakDbfs, v.backoffSteps, v.differencePass ? "PASS" : "FAIL");
        CHECK(v.state == RenderState::Ready);
        CHECK(v.removedRmsDb < -10.0 && v.removedRmsDb > -80.0); // it removed something, and not the music
        CHECK(!v.reportText.empty() && v.reportJson.find("\"preset\"") != std::string::npos);
        CHECK(s.removedOverview(p) != nullptr);
    }
    CHECK(e.sourceAvailable(Source::Gentle) && e.sourceAvailable(Source::Deep));
    CHECK(e.sourceAvailable(Source::GentleRemoved) && e.sourceAvailable(Source::DeepRemoved));
    // Deep takes out at least as much as Gentle
    CHECK(s.render(clean::Preset::DeepClean).removedRmsDb >= s.render(clean::Preset::GentleClean).removedRmsDb - 0.5);

    // the studio plays exactly what the command-line chain produces (deterministic, float32)
    AudioBuffer ref;
    auto rep = clean::runAutoChain(input, clean::presetSettings(clean::Preset::GentleClean), ref);
    CHECK(rep.has_value());
    const Track* g = s.track(Slot::Gentle);
    std::size_t diff = 0;
    for (int c = 0; c < 2; ++c)
        for (std::size_t i = 0; i < ref.frames(); ++i) diff += g->sample(i, c) != static_cast<float>(ref.channel(c)[i]);
    CHECK(diff == 0);

    // switching to the finished render while playing
    e.selectSource(Source::Deep);
    for (int k = 0; k < 4; ++k) e.render(buf.data(), 512, 2);
    CHECK(e.audibleSource() == Source::Deep);
}

TEST(session_export_writes_clean_difference_and_report) {
    PlaybackEngine e;
    StudioSession s(e);
    auto song = dirtySong(2.0);
    const auto input = song;
    const auto dir = tempDir("cw_studio_export");
    s.openBuffer(std::move(song), (dir / "My Song.wav").string(), "WAV FLOAT32", true);
    CHECK(!s.exportResult(clean::Preset::GentleClean).has_value()); // not rendered yet
    s.startRender(clean::Preset::GentleClean);
    CHECK(s.waitForRenders(300.0));
    auto files = s.exportResult(clean::Preset::GentleClean);
    CHECK(files.has_value());
    if (!files) { INFO("%s", files.error().c_str()); return; }
    CHECK(files->size() == 4);
    CHECK(std::filesystem::exists(dir / "My Song_GENTLE_CLEAN.wav"));
    CHECK(std::filesystem::exists(dir / "My Song_GENTLE_CLEAN_DIFFERENCE.wav"));
    CHECK(std::filesystem::exists(dir / "My Song_GENTLE_CLEAN_report.json"));
    CHECK(std::filesystem::exists(dir / "My Song_GENTLE_CLEAN_report.txt"));
    auto cleanBack = decodeSongFile(pathToUtf8(dir / "My Song_GENTLE_CLEAN.wav"));
    auto diffBack = decodeSongFile(pathToUtf8(dir / "My Song_GENTLE_CLEAN_DIFFERENCE.wav"));
    CHECK(cleanBack.has_value() && diffBack.has_value());
    if (!cleanBack || !diffBack) return;
    const Track* g = s.track(Slot::Gentle);
    std::size_t notExact = 0;
    double nullErr = 0.0;
    for (int c = 0; c < 2; ++c)
        for (std::size_t i = 0; i < g->frames; ++i) {
            notExact += cleanBack->audio.channel(c)[i] != static_cast<double>(g->sample(i, c));
            // clean + difference must rebuild the original (null test)
            nullErr = std::max(nullErr, std::fabs(cleanBack->audio.channel(c)[i] + diffBack->audio.channel(c)[i] - input.channel(c)[i]));
        }
    INFO("exported clean vs played track: %zu differing samples; clean + difference vs original: max error %.3g", notExact, nullErr);
    CHECK(notExact == 0);
    CHECK(nullErr < 1e-6);
    std::filesystem::remove_all(dir);
}

TEST(session_opening_new_song_discards_running_render) {
    PlaybackEngine e;
    StudioSession s(e);
    s.openBuffer(dirtySong(3.0), "/tmp/a.wav", "WAV", true);
    s.startRender(clean::Preset::DeepClean);
    s.openBuffer(dirtySong(1.0), "/tmp/b.wav", "WAV", true); // while the first render still runs
    CHECK(s.render(clean::Preset::DeepClean).state == RenderState::NotStarted);
    CHECK_NEAR(s.song().durationSeconds, 1.0, 1e-9);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    s.poll();
    CHECK(!e.sourceAvailable(Source::Deep));
    s.startRender(clean::Preset::DeepClean);
    CHECK(s.waitForRenders(300.0));
    CHECK(s.render(clean::Preset::DeepClean).state == RenderState::Ready);
    CHECK(s.track(Slot::Deep)->frames == s.track(Slot::Original)->frames);
    s.closeSong();
    CHECK(!s.song().loaded && !e.sourceAvailable(Source::Before));
}

TEST(session_parallel_renders_when_allowed) {
    PlaybackEngine e;
    StudioSession s(e);
    s.setParallelRenders(2);
    s.openBuffer(dirtySong(1.5), "/tmp/p.wav", "WAV", true);
    s.startRender(clean::Preset::GentleClean);
    s.startRender(clean::Preset::DeepClean);
    CHECK(s.render(clean::Preset::DeepClean).state == RenderState::Running);
    CHECK(s.waitForRenders(300.0));
    CHECK(s.render(clean::Preset::GentleClean).state == RenderState::Ready);
    CHECK(s.render(clean::Preset::DeepClean).state == RenderState::Ready);
}

TEST(omega_explicit_scan_approval_export){
    auto dir=tempDir("cw_omega_proof");
    PlaybackEngine engine;
    StudioSession session(engine);
    AudioBuffer b(1,44100,44100);
    for(size_t i=0;i<b.frames();++i)b.channel(0)[i]=.2*std::sin(.05*double(i)+.3);
    std::fill_n(b.data(0)+20000,10,0.);
    auto src=pathToUtf8(dir/"Proof.wav");
    CHECK(writeWavUtf8(src,b,{SampleFormat::Pcm24}).has_value());
    auto bytes=readFileBytes(src);
    CHECK(session.openFile(src).has_value());
    auto p=clean::Preset::GentleClean;
    CHECK(!session.scanning()&&!session.survey()&&!session.approve(p,16));
    session.analyze();
    for(int i=0;i<3000&&session.scanning();++i){session.poll();std::this_thread::sleep_for(std::chrono::milliseconds(10));}
    CHECK(session.survey()!=nullptr);
    if(!session.survey())return;
    CHECK(session.survey()->facts.sourceSha256.size()==64);
    CHECK(session.survey()->gaps.size()==1);
    CHECK(session.saveSurvey().has_value());
    CHECK(!session.saveSurvey().has_value());
    CHECK(!session.approve(p,0)&&!session.approve(p,32));
    CHECK(session.render(p).state==RenderState::NotStarted);
    CHECK(session.approve(p,16,true));
    CHECK(session.waitForRenders(60));
    CHECK(engine.sourceAvailable(Source::GentleAdded));
    CHECK(!engine.sourceAvailable(Source::DeepAdded));
    auto paths=session.exportResult(p);
    CHECK(paths&&paths->size()==7);
    auto part=decodeSongFile(pathToUtf8(dir/"Proof_GENTLE_CLEAN_ENGINE_GAP.wav"));
    CHECK(engine.sourceAvailable(engineSource(false,4)));
    CHECK(!engine.sourceAvailable(engineSource(false,0)));
    CHECK(!session.exportResult(p));
    auto added=decodeSongFile(pathToUtf8(dir/"Proof_GENTLE_CLEAN_ADDED.wav"));
    auto diff=decodeSongFile(pathToUtf8(dir/"Proof_GENTLE_CLEAN_DIFFERENCE.wav"));
    CHECK(added&&diff);
    CHECK(part&&added&&part->audio.channel(0)==added->audio.channel(0));
    if(added&&diff){
        size_t leaked=0,edited=0;
        for(size_t i=0;i<b.frames();++i){
            double v=added->audio.channel(0)[i];
            leaked+=v!=-diff->audio.channel(0)[i]||((i<20000||i>=20010)&&v!=0);
            edited+=v!=0;
        }
        CHECK(leaked==0&&edited==10);
    }
    CHECK(readFileBytes(src)==bytes);
    session.closeSong();
    CHECK(!session.survey()&&!engine.sourceAvailable(Source::GentleAdded));
    std::filesystem::remove_all(dir);
}
TEST(omega_silent_rates_and_neutral){
    for(auto rate:{44100,48000,88200,96000,176400,192000})for(int channels:{1,2}){
        AudioBuffer x(channels,size_t(rate/10),rate),y;
        omega::Control ctl;
        auto plan=omega::scan(x,"",ctl);
        CHECK(plan.available==0);
        omega::restore(x,plan,0,clean::Preset::GentleClean,y,ctl);
        CHECK(x.sameShape(y)&&x.sampleRate()==y.sampleRate()&&x.channel(0)==y.channel(0));
    }
}
TEST(omega_tile_boundary_and_cancel){
    auto x=dirtySong(5.2);
    for(int c=0;c<2;++c)for(size_t i=0;i<x.frames();++i)
        x.channel(c)[i]+=.04*std::sin(1.3*double(i));
    omega::Control ctl;
    auto plan=omega::scan(x,"",ctl);
    AudioBuffer y;
    CHECK((plan.available&7)!=0);
    auto r=omega::restore(x,plan,plan.available&7,clean::Preset::GentleClean,y,ctl);
    CHECK(y.sameShape(x)&&r.stages.size()>=3);
    for(size_t i:{192000u,204000u}){
        auto d=[&](size_t j){return y.channel(0)[j]-x.channel(0)[j];};
        double pk=0;
        for(size_t j=i-2400;j<i+2400;++j)if(j!=i)pk=std::max(pk,std::abs(d(j)-d(j-1)));
        CHECK(std::abs(d(i)-d(i-1))<=2*pk+1e-7);
    }
    ctl.stop=true;
    bool stopped=false;
    try{omega::restore(x,plan,0,clean::Preset::GentleClean,y,ctl);}catch(const std::runtime_error&){stopped=true;}
    CHECK(stopped);
}
#include "apps/listening_lab/Trial.h"
TEST(omega_abx_hidden_assignment){
    listening::Trial trial(15);
    trial.answer(true);CHECK(trial.count==0);
    int n=0;
    for(int i=0;i<20;i++){
        CHECK(!trial.play(0)&&trial.play(1));
        bool b=trial.play(2);
        CHECK(trial.play(2)==b&&trial.ready());
        trial.answer(b);
        n+=b;
    }
    CHECK(n>0&&n<20&&trial.correct==20&&!trial.ready());
}

TEST(residual_capture_neutrality_and_ledger_failure){
    auto x=dirtySong(4.4);
    omega::Control ctl;
    auto plan=omega::scan(x,"",ctl);
    // Force all spectral candidates to exercise overlapping accepted masks.
    plan.available|=7;
    for(auto& cell:plan.map) cell.flags|=7;
    AudioBuffer captured,plain;
    residual::Ledger ledger;
    omega::restore(x,plan,7,clean::Preset::GentleClean,plain,ctl);
    omega::restore(x,plan,7,clean::Preset::GentleClean,captured,ctl,&ledger);
    for(int c=0;c<x.channels();++c)CHECK(captured.channel(c)==plain.channel(c));
    CHECK(ledger.maxError<5e-7);
    CHECK(ledger.audio[3].empty()&&ledger.audio[4].empty());
    ledger.audio[1][10]+=.001f;
    bool caught=false;
    try{ledger.verify(x,captured);}catch(const std::runtime_error&){caught=true;}
    CHECK(caught);
}

TEST(clip_estimates_export_float_headroom_and_stage){
    auto dir=tempDir("cw_clip_proof");
    PlaybackEngine engine;
    StudioSession session(engine);
    AudioBuffer x(1,48000,48000);
    for(int j=-6;j<=6;j++)x.channel(0)[20000+j]=std::min(1.,1.04-.006*j*j);
    auto src=pathToUtf8(dir/"Rail.wav");
    CHECK(writeWavUtf8(src,x,{SampleFormat::Pcm16}).has_value());
    auto bytes=readFileBytes(src);
    CHECK(session.openFile(src).has_value());
    session.analyze();
    for(int i=0;i<3000&&session.scanning();++i){session.poll();std::this_thread::sleep_for(std::chrono::milliseconds(10));}
    auto p=clean::Preset::GentleClean;
    CHECK(session.survey()&&session.survey()->peaks.size()==1);
    CHECK(session.approve(p,omega::Clip,true));
    CHECK(session.waitForRenders(60));
    CHECK(engine.sourceAvailable(engineSource(false,5)));
    auto paths=session.exportResult(p);
    CHECK(paths.has_value());
    auto restored=decodeSongFile(pathToUtf8(dir/"Rail_GENTLE_CLEAN.wav"));
    auto correction=decodeSongFile(pathToUtf8(dir/"Rail_GENTLE_CLEAN_ENGINE_CLIP.wav"));
    CHECK(restored&&correction);
    if(restored&&correction){
        CHECK_NEAR(restored->audio.channel(0)[20000],1.04,.0002);
        CHECK_NEAR(correction->audio.channel(0)[20000],.04,.0002);
    }
    CHECK(readFileBytes(src)==bytes);
    session.closeSong();
    std::filesystem::remove_all(dir);
}
