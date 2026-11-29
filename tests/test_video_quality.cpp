#include "iptv360/video_quality.hpp"

#include <iostream>

int main() {
    using namespace iptv360;
    VideoQualitySettings settings;
    AdaptiveQualityController adaptive(settings);

    auto decision = adaptive.update({9000000, 30.0f, 12.0f, 0.0f});
    if (decision.maximum_height != VideoResolution::R480) return 1;
    for (int i = 0; i < 3; ++i)
        decision = adaptive.update({12000000, 30.0f, 12.0f, 0.0f});
    if (decision.maximum_height != VideoResolution::R576) {
        std::cerr << "Adaptive controller did not step up after sustained headroom\n";
        return 1;
    }

    decision = adaptive.update({500000, 18.0f, 1.0f, 0.20f});
    if (decision.maximum_height != VideoResolution::R480 || !decision.changed) {
        std::cerr << "Adaptive controller did not step down under load\n";
        return 1;
    }

    settings.mode = VideoQualityMode::Manual;
    settings.manual_resolution = VideoResolution::R720;
    adaptive.configure(settings);
    decision = adaptive.update({100000, 5.0f, 0.1f, 0.9f});
    if (decision.maximum_height != VideoResolution::R720) return 1;

    const auto restored = parse_video_quality(serialize_video_quality(settings));
    if (restored.mode != settings.mode || restored.manual_resolution != settings.manual_resolution) return 1;
    if (parse_video_quality("bad").mode != VideoQualityMode::Automatic) return 1;

    std::cout << "All video quality tests passed.\n";
    return 0;
}
