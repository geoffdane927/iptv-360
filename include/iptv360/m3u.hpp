#pragma once

#include <string>
#include <vector>

namespace iptv360 {

struct Channel {
    std::string name;
    std::string url;
    std::string tvg_id;
    std::string tvg_name;
    std::string tvg_logo;
    std::string group_title;
    std::string user_agent;
};

struct Playlist {
    std::string name;
    std::vector<Channel> channels;
    std::vector<std::string> warnings;
};

/// Parse an M3U/M3U8 document already loaded into memory.
/// Supports EXTINF attributes in quoted or unquoted form and preserves channel order.
/// Network fetching and playlist persistence are intentionally separate layers.
Playlist parse_m3u(const std::string& text);

} // namespace iptv360
