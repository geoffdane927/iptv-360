#pragma once

#include <cstdint>
#include <string>

#include "iptv360/video_quality.hpp"

namespace iptv360 {

enum class PlaybackState {
    Stopped,
    Preparing,
    Playing,
    Paused,
    Buffering,
    Failed
};

enum class MediaKind {
    Unknown,
    Hls,
    MpegTs,
    Mp4,
    Wmv
};

struct PlaybackInfo {
    PlaybackState state = PlaybackState::Stopped;
    MediaKind kind = MediaKind::Unknown;
    std::string url;
    std::string message;
    std::uint64_t position_ms = 0;
    std::uint64_t duration_ms = 0;
    bool seekable = false;
};

struct BackendStatus {
    PlaybackState state = PlaybackState::Stopped;
    std::string message;
    std::uint64_t position_ms = 0;
    std::uint64_t duration_ms = 0;
    bool seekable = false;
    std::uint64_t throughput_bps = 0;
    float decode_fps = 0.0f;
    float buffer_seconds = 0.0f;
    float dropped_frame_ratio = 0.0f;
};

// Platform implementations own the actual demuxer/decoder and audio/video output.
// They must not retain the URL after stop() unless documented by that implementation.
class PlaybackBackend {
public:
    virtual ~PlaybackBackend() = default;
    virtual bool open(const std::string& url, std::string& error) = 0;
    virtual void play() = 0;
    virtual void pause() = 0;
    virtual void stop() = 0;
    virtual bool seek(std::uint64_t position_ms) = 0;
    virtual BackendStatus poll() = 0;
    // Return true only if the backend can switch to a compatible rendition at
    // or below this height. A false return leaves the stream unchanged.
    virtual bool set_max_resolution(VideoResolution) { return false; }
};

class PlaybackEngine {
public:
    explicit PlaybackEngine(PlaybackBackend& backend);

    bool open(const std::string& url);
    void play();
    void pause();
    void stop();
    bool seek(std::uint64_t position_ms);
    void configure_quality(VideoQualitySettings settings);
    const VideoQualityDecision& quality_decision() const { return quality_decision_; }
    const PlaybackInfo& update();

    const PlaybackInfo& info() const { return info_; }

private:
    static MediaKind detect_kind(const std::string& url);
    PlaybackBackend& backend_;
    PlaybackInfo info_;
    AdaptiveQualityController quality_controller_;
    VideoQualityDecision quality_decision_;
};

} // namespace iptv360
