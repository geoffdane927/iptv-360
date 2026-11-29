#include "iptv360/playback.hpp"

#include <algorithm>
#include <cctype>

namespace iptv360 {
namespace {
std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}
}

PlaybackEngine::PlaybackEngine(PlaybackBackend& backend) : backend_(backend), quality_controller_() {}

MediaKind PlaybackEngine::detect_kind(const std::string& url) {
    const auto value = lower(url);
    const auto query = value.find_first_of("?#");
    const auto path = value.substr(0, query);
    if (path.size() >= 5 && path.compare(path.size() - 5, 5, ".m3u8") == 0) return MediaKind::Hls;
    if (path.size() >= 3 && path.compare(path.size() - 3, 3, ".ts") == 0) return MediaKind::MpegTs;
    if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".mp4") == 0) return MediaKind::Mp4;
    if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".wmv") == 0) return MediaKind::Wmv;
    return MediaKind::Unknown;
}

bool PlaybackEngine::open(const std::string& url) {
    stop();
    if (url.empty() || (url.rfind("http://", 0) != 0 && url.rfind("https://", 0) != 0)) {
        info_.state = PlaybackState::Failed;
        info_.message = "A valid HTTP or HTTPS stream URL is required.";
        return false;
    }

    info_ = {};
    info_.state = PlaybackState::Preparing;
    info_.url = url;
    info_.kind = detect_kind(url);

    std::string error;
    if (!backend_.open(url, error)) {
        info_.state = PlaybackState::Failed;
        info_.message = error.empty() ? "The playback backend could not open this stream." : error;
        return false;
    }
    quality_controller_.reset();
    quality_decision_ = quality_controller_.update({});
    backend_.set_max_resolution(quality_decision_.maximum_height);
    backend_.play();
    info_.state = PlaybackState::Buffering;
    info_.message = "Opening stream...";
    return true;
}

void PlaybackEngine::play() {
    if (info_.state != PlaybackState::Paused && info_.state != PlaybackState::Buffering) return;
    backend_.play();
}

void PlaybackEngine::pause() {
    if (info_.state != PlaybackState::Playing && info_.state != PlaybackState::Buffering) return;
    backend_.pause();
    info_.state = PlaybackState::Paused;
}

void PlaybackEngine::stop() {
    if (info_.state != PlaybackState::Stopped) backend_.stop();
    info_ = {};
    info_.state = PlaybackState::Stopped;
}

void PlaybackEngine::configure_quality(VideoQualitySettings settings) {
    quality_controller_.configure(settings);
    quality_decision_ = quality_controller_.update({});
    if (info_.state != PlaybackState::Stopped && info_.state != PlaybackState::Failed)
        backend_.set_max_resolution(quality_decision_.maximum_height);
}

bool PlaybackEngine::seek(std::uint64_t position_ms) {
    if (!info_.seekable) return false;
    return backend_.seek(std::min(position_ms, info_.duration_ms));
}

const PlaybackInfo& PlaybackEngine::update() {
    if (info_.state == PlaybackState::Stopped || info_.state == PlaybackState::Failed) return info_;
    const auto status = backend_.poll();
    const StreamMetrics metrics{status.throughput_bps, status.decode_fps,
                                status.buffer_seconds, status.dropped_frame_ratio};
    quality_decision_ = quality_controller_.update(metrics);
    if (quality_decision_.changed)
        backend_.set_max_resolution(quality_decision_.maximum_height);
    info_.state = status.state;
    info_.position_ms = status.position_ms;
    info_.duration_ms = status.duration_ms;
    info_.seekable = status.seekable;
    if (!status.message.empty()) info_.message = status.message;
    return info_;
}

} // namespace iptv360
