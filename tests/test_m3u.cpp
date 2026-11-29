#include "iptv360/m3u.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}
}

int main() {
    const std::string sample =
        "\xEF\xBB\xBF#EXTM3U\r\n"
        "#EXTINF:-1 tvg-id=\"news.ca\" tvg-name=\"News HD\" "
        "tvg-logo=\"https://example.test/logo.png\" group-title=\"News\",News HD\r\n"
        "https://example.test/live/news.m3u8\r\n"
        "#EXTINF:-1 group-title=\"Movies\",Movie Channel\n"
        "http://example.test/movie.ts\n";

    const auto playlist = iptv360::parse_m3u(sample);
    require(playlist.channels.size() == 2, "two channels parsed");
    require(playlist.channels[0].name == "News HD", "display name parsed");
    require(playlist.channels[0].tvg_id == "news.ca", "tvg-id parsed");
    require(playlist.channels[0].tvg_logo == "https://example.test/logo.png", "logo parsed");
    require(playlist.channels[0].group_title == "News", "group parsed");
    require(playlist.channels[0].url == "https://example.test/live/news.m3u8", "first URL parsed");
    require(playlist.channels[1].name == "Movie Channel", "second display name parsed");
    require(playlist.channels[1].url == "http://example.test/movie.ts", "second URL parsed");

    const auto incomplete = iptv360::parse_m3u("#EXTM3U\n#EXTINF:-1,No URL\n");
    require(incomplete.channels.empty(), "incomplete entry not emitted");
    require(!incomplete.warnings.empty(), "incomplete entry warning emitted");

    const auto missing_header = iptv360::parse_m3u("#EXTINF:-1,Plain\nhttps://example.test/a\n");
    require(missing_header.channels.size() == 1, "best-effort parsing works without header");
    require(!missing_header.warnings.empty(), "missing header warning emitted");

    std::cout << "All IPTV-360 M3U tests passed.\n";
    return 0;
}
