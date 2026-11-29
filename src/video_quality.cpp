#include "iptv360/video_quality.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <iterator>

namespace iptv360 {
namespace {
constexpr VideoResolution kLadder[] = {
    VideoResolution::R240, VideoResolution::R360, VideoResolution::R480,
    VideoResolution::R576, VideoResolution::R720, VideoResolution::R1080
};
struct Rendition {
    VideoResolution height;
    std::uint64_t bitrate;
};
constexpr Rendition kRenditions[] = {
    {VideoResolution::R240, 350000},
    {VideoResolution::R360, 700000},
    {VideoResolution::R480, 1400000},
    {VideoResolution::R576, 2100000},
    {VideoResolution::R720, 3500000},
    {VideoResolution::R1080, 6500000}
};
std::size_t index_of(VideoResolution value) {
    for (std::size_t i = 0; i < sizeof(kLadder) / sizeof(kLadder[0]); ++i)
        if (kLadder[i] == value) return i;
    return 2;
}
VideoResolution clamp_resolution(unsigned value) {
    for (auto it = std::begin(kLadder); it != std::end(kLadder); ++it)
        if (static_cast<unsigned>(*it) == value) return *it;
    return VideoResolution::R720;
}
std::uint64_t bitrate_for(VideoResolution height) {
    return kRenditions[index_of(height)].bitrate;
}
}

AdaptiveQualityController::AdaptiveQualityController(VideoQualitySettings settings) {
    configure(settings);
}

void AdaptiveQualityController::configure(VideoQualitySettings settings) {
    settings_ = settings;
    if (settings_.mode == VideoQualityMode::Manual)
        current_ = settings_.manual_resolution;
    else if (index_of(current_) > index_of(VideoResolution::R480))
        current_ = VideoResolution::R480;
    healthy_windows_ = 0;
}

void AdaptiveQualityController::reset() {
    current_ = settings_.mode == VideoQualityMode::Manual
        ? settings_.manual_resolution : VideoResolution::R480;
    healthy_windows_ = 0;
}

VideoQualityDecision AdaptiveQualityController::update(const StreamMetrics& m) {
    if (settings_.mode == VideoQualityMode::Manual) {
        const bool changed = current_ != settings_.manual_resolution;
        current_ = settings_.manual_resolution;
        return {current_, changed, "Manual resolution selected"};
    }

    const std::size_t current_index = index_of(current_);
    const bool decode_unhealthy =
        (m.decode_fps > 0.0f && m.decode_fps < 25.0f) ||
        m.dropped_frame_ratio > 0.08f;
    const bool buffer_unhealthy = m.buffer_seconds > 0.0f && m.buffer_seconds < 2.5f;
    const bool bandwidth_unhealthy =
        m.throughput_bps > 0 && m.throughput_bps < bitrate_for(current_) * 12 / 10;

    if (decode_unhealthy || buffer_unhealthy || bandwidth_unhealthy) {
        healthy_windows_ = 0;
        if (current_index > 0) {
            current_ = kLadder[current_index - 1];
            return {current_, true, decode_unhealthy ? "Decoder falling behind" :
                buffer_unhealthy ? "Buffer running low" : "Network bandwidth too low"};
        }
        return {current_, false, "At minimum resolution; buffering may continue"};
    }

    const std::size_t next_index = current_index + 1;
    if (next_index < sizeof(kLadder) / sizeof(kLadder[0])) {
        const bool bandwidth_headroom = m.throughput_bps >= bitrate_for(kLadder[next_index]) * 16 / 10;
        const bool decode_headroom = m.decode_fps >= 29.0f;
        const bool buffer_headroom = m.buffer_seconds >= 8.0f;
        const bool no_drops = m.dropped_frame_ratio < 0.02f;
        if (bandwidth_headroom && decode_headroom && buffer_headroom && no_drops) {
            if (++healthy_windows_ >= 3) {
                current_ = kLadder[next_index];
                healthy_windows_ = 0;
                return {current_, true, "Network and decoder have sustained headroom"};
            }
        } else {
            healthy_windows_ = 0;
        }
    } else {
        healthy_windows_ = 0;
    }
    return {current_, false, "Quality stable"};
}

std::string serialize_video_quality(const VideoQualitySettings& s) {
    std::ostringstream out;
    out << "IPTV360-VIDEO 1\n"
        << static_cast<unsigned>(s.mode) << ' '
        << static_cast<unsigned>(s.manual_resolution) << '\n';
    return out.str();
}

VideoQualitySettings parse_video_quality(const std::string& text) {
    VideoQualitySettings result;
    std::istringstream in(text);
    std::string header;
    unsigned mode = 0, resolution = 720;
    if (!std::getline(in, header) || header != "IPTV360-VIDEO 1" ||
        !(in >> mode >> resolution) || mode > 1) return result;
    result.mode = static_cast<VideoQualityMode>(mode);
    result.manual_resolution = clamp_resolution(resolution);
    return result;
}

const char* video_resolution_name(VideoResolution resolution) {
    switch (resolution) {
    case VideoResolution::R240: return "240p";
    case VideoResolution::R360: return "360p";
    case VideoResolution::R480: return "480p";
    case VideoResolution::R576: return "576p";
    case VideoResolution::R720: return "720p";
    case VideoResolution::R1080: return "1080p";
    }
    return "720p";
}

} // namespace iptv360
