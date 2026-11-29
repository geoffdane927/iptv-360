#include "iptv360/main_menu.hpp"
#include "iptv360/playback.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool value, const char* message) {
    if (!value) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

class FakeBackend final : public iptv360::PlaybackBackend {
public:
    bool open(const std::string& url, std::string& error) override {
        opened = url;
        if (url.find("reject") != std::string::npos) {
            error = "Test backend rejected stream.";
            return false;
        }
        return true;
    }
    void play() override { status.state = iptv360::PlaybackState::Playing; }
    void pause() override { status.state = iptv360::PlaybackState::Paused; }
    void stop() override { status = {}; stopped = true; }
    bool seek(std::uint64_t value) override { sought = value; return true; }
    iptv360::BackendStatus poll() override { return status; }
    bool set_max_resolution(iptv360::VideoResolution value) override { selected_resolution = value; ++quality_changes; return true; }

    std::string opened;
    iptv360::BackendStatus status;
    std::uint64_t sought = 0;
    bool stopped = false;
    iptv360::VideoResolution selected_resolution = iptv360::VideoResolution::R480;
    int quality_changes = 0;
};
}

int main() {
    iptv360::MainMenu menu;
    require(menu.items().size() == 6, "main menu has six destinations");
    require(menu.selected_item().action == iptv360::MenuAction::LiveTv, "Live TV is initial selection");
    require(menu.activate() == iptv360::MenuAction::LiveTv, "confirm resolves selected destination");
    menu.handle(iptv360::MenuInput::Down);
    require(menu.selected_item().action == iptv360::MenuAction::Guide, "down selects guide");
    require(menu.activate() == iptv360::MenuAction::Guide, "selected guide destination activates");
    menu.handle(iptv360::MenuInput::Up);
    require(menu.selected_index() == 0, "up returns to first item");
    menu.handle(iptv360::MenuInput::Up);
    require(menu.selected_index() == 5, "up wraps to final item");
    menu.handle(iptv360::MenuInput::Back);
    require(menu.selected_index() == 0, "back resets selection");

    FakeBackend backend;
    iptv360::PlaybackEngine player(backend);
    iptv360::VideoQualitySettings manual_quality;
    manual_quality.mode = iptv360::VideoQualityMode::Manual;
    manual_quality.manual_resolution = iptv360::VideoResolution::R720;
    player.configure_quality(manual_quality);
    require(player.open("https://media.example/live/index.m3u8?token=abc"), "valid HLS URL opens");
    require(backend.selected_resolution == iptv360::VideoResolution::R720, "manual quality reaches backend on open");
    require(player.info().state == iptv360::PlaybackState::Buffering, "open enters buffering");
    require(player.info().kind == iptv360::MediaKind::Hls, "HLS kind detected despite query string");
    player.update();
    require(player.info().state == iptv360::PlaybackState::Playing, "backend state polled");
    iptv360::VideoQualitySettings automatic_quality;
    player.configure_quality(automatic_quality);
    backend.status.throughput_bps = 400000;
    backend.status.decode_fps = 17.0f;
    backend.status.buffer_seconds = 1.0f;
    backend.status.dropped_frame_ratio = 0.15f;
    player.update();
    require(backend.selected_resolution == iptv360::VideoResolution::R360,
            "automatic quality responds to poor decode, buffer and bandwidth metrics");
    player.pause();
    require(player.info().state == iptv360::PlaybackState::Paused, "pause updates state");
    require(!player.seek(1000), "non-seekable live stream rejects seek");
    player.stop();
    require(player.info().state == iptv360::PlaybackState::Stopped, "stop clears playback state");
    require(backend.stopped, "stop reaches backend");

    require(!player.open("file:///local/video.mp4"), "non-http URL rejected");
    require(player.info().state == iptv360::PlaybackState::Failed, "invalid URL reports failure");
    require(!player.open("https://media.example/reject.ts"), "backend open error propagated");
    require(player.info().message == "Test backend rejected stream.", "backend error message retained");

    std::cout << "All IPTV-360 app tests passed.\n";
    return 0;
}
