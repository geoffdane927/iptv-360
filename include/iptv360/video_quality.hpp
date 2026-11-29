#pragma once

#include <cstdint>
#include <string>

namespace iptv360 {

enum class VideoQualityMode : std::uint8_t {
    Automatic = 0,
    Manual = 1
};

enum class VideoResolution : std::uint16_t {
    R240 = 240,
    R360 = 360,
    R480 = 480,
    R576 = 576,
    R720 = 720,
    R1080 = 1080
};

struct VideoQualitySettings {
    VideoQualityMode mode = VideoQualityMode::Automatic;
    VideoResolution manual_resolution = VideoResolution::R720;
};

struct StreamMetrics {
    // Measured payload throughput over a rolling window, in bits per second.
    std::uint64_t throughput_bps = 0;
    // Decoded frames per second over the same window.
    float decode_fps = 0.0f;
    // Seconds of playable media buffered ahead of the playhead.
    float buffer_seconds = 0.0f;
    // Fraction of frames missed/dropped in the recent window, 0..1.
    float dropped_frame_ratio = 0.0f;
};

struct VideoQualityDecision {
    VideoResolution maximum_height = VideoResolution::R480;
    bool changed = false;
    const char* reason = "Waiting for stream measurements";
};

// Chooses a ceiling for an HLS/master-playlist rendition selector. It does not
// transcode a stream or resize decoded frames. Call once per measurement window.
class AdaptiveQualityController {
public:
    explicit AdaptiveQualityController(VideoQualitySettings settings = {});
    void configure(VideoQualitySettings settings);
    void reset();
    VideoQualityDecision update(const StreamMetrics& metrics);
    VideoResolution current() const { return current_; }

private:
    VideoQualitySettings settings_;
    VideoResolution current_ = VideoResolution::R480;
    unsigned healthy_windows_ = 0;
};

std::string serialize_video_quality(const VideoQualitySettings& settings);
VideoQualitySettings parse_video_quality(const std::string& text);
const char* video_resolution_name(VideoResolution resolution);

} // namespace iptv360
