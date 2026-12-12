#pragma once
// HEM CounterWave Studio - session model (everything the studio window shows, with no GUI code).
//
// Import is neutral. Survey and candidate approval are separate operations.
#include "core/continuum/Survey.h"
#include "apps/studio/PlaybackEngine.h"
#include "core/audio/AudioBuffer.h"
#include "engines/clean/AutoChain.h"

#include <chrono>
#include <expected>
#include <memory>
#include <string>
#include <vector>

namespace cw::studio {

// Waveform overview: min/max per bucket of frames, all channels combined.
struct Overview {
    std::size_t bucket = 256;
    std::vector<float> mn, mx;
};
Overview buildOverview(const Track& t, std::size_t bucket = 256);
// Overview of (a - b), for "what was removed" lanes.
Overview buildDifferenceOverview(const Track& a, const Track& b, std::size_t bucket = 256);
struct ColumnPeak { float mn = 0.f, mx = 0.f; };
// Min/max over frames [f0, f1). Uses the buckets when the span covers whole buckets, raw samples otherwise.
ColumnPeak overviewRange(const Overview& ov, std::size_t f0, std::size_t f1, const Track* raw, const Track* rawMinus = nullptr);

Track toTrack(const AudioBuffer& b);

enum class RenderState { NotStarted, Queued, Running, Ready, Failed };

struct RenderView {
    RenderState state = RenderState::NotStarted;
    double elapsedSeconds = 0.0;  // running time, or how long the finished render took
    std::string error;
    std::string reportText;       // plain-English chain report
    std::string reportJson;
    double removedRmsDb = -400.0; // level of (original - clean) relative to the original, whole song
    double removedPeakDbfs = -400.0;
    double outputPeakDbfs = -400.0;
    int backoffSteps = 0;
    bool differencePass = true;
};

struct SongView {
    bool loaded = false;
    std::string path;             // UTF-8
    std::string name;             // file name only
    std::string formatLabel;
    bool lossless = true;
    int channels = 0;
    double sampleRate = 0.0;
    double durationSeconds = 0.0;
    double peakDbfs = -400.0;
};

class StudioSession {
public:
    explicit StudioSession(PlaybackEngine& engine);
    ~StudioSession();
    StudioSession(const StudioSession&) = delete;
    StudioSession& operator=(const StudioSession&) = delete;

    // Decode a WAV / FLAC / MP3 file. The audio callback must not be running (see the header comment).
    std::expected<void, std::string> openFile(const std::string& utf8Path);
    // Same, from audio already in memory (tests, generated material).
    void openBuffer(AudioBuffer audio, const std::string& displayPath, const std::string& formatLabel, bool lossless);
    void closeSong();

    // Start a background render (no-op if already queued, running or ready for this song). Renders run one at a
    // time by default: a full-song render needs several GB of memory, so Deep waits for Gentle unless
    // setParallelRenders(2) allows both at once.
    void startRender(clean::Preset p); // legacy test entry
    void analyze();
    bool approve(clean::Preset,unsigned,bool capture=false);
    const omega::Survey* survey() const { return survey_.get(); }
    bool scanning() const { return scan_!=nullptr; }
    const std::string& scanError() const { return scanError_; }
    int progress() const;
    void cancel();
    std::expected<std::string,std::string> saveSurvey() const;
    void setParallelRenders(int n) noexcept { parallel_ = n < 1 ? 1 : n; }
    // Adopt finished renders. Returns true if anything changed (new track published, failure recorded).
    bool poll();
    // Test helper: block until no render is running (or timeout). Calls poll().
    bool waitForRenders(double timeoutSeconds);

    const SongView& song() const noexcept { return song_; }
    RenderView render(clean::Preset p) const;
    const Track* track(Slot s) const noexcept;
    const Overview* overview(Slot s) const noexcept;
    const Overview* removedOverview(clean::Preset p) const noexcept;

    // Writes <song>_<PRESET>_CLEAN.wav (32-bit float), <song>_<PRESET>_CLEAN_DIFFERENCE.wav and the report
    // (.json + .txt) next to the song, or into 'folder' when given. Returns the written paths.
    std::expected<std::vector<std::string>, std::string> exportResult(clean::Preset p, const std::string& folderUtf8 = {}) const;

private:
    struct ScanJob;
    std::shared_ptr<ScanJob> scan_;
    std::shared_ptr<const omega::Survey> survey_;
    std::string scanError_,sha_;
    struct Job;
    struct Lane {
        unsigned approved=0;
        bool capture=false;
        std::array<std::unique_ptr<Track>,residual::count> parts;
        std::array<std::unique_ptr<Overview>,residual::count> partViews;
        std::shared_ptr<Job> job;
        std::unique_ptr<Track> track;
        std::unique_ptr<Overview> overview, removed;
        RenderView view;
    };
    Lane& lane(clean::Preset p) { return p == clean::Preset::GentleClean ? gentle_ : deep_; }
    const Lane& lane(clean::Preset p) const { return p == clean::Preset::GentleClean ? gentle_ : deep_; }
    void resetLanes();
    void launch(clean::Preset p);
    int running() const;
    void startQueued();

    PlaybackEngine& engine_;
    SongView song_;
    std::shared_ptr<const AudioBuffer> original_;
    std::unique_ptr<Track> originalTrack_;
    std::unique_ptr<Overview> originalOverview_;
    Lane gentle_, deep_;
    int parallel_ = 1;
};

} // namespace cw::studio
