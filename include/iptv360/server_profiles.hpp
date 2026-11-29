#pragma once

#include <string>
#include <vector>

namespace iptv360 {

struct ServerProfile {
    std::string id;
    std::string name;
    std::string playlist_url;
    std::string epg_url;
};

struct ProfileDocument {
    std::vector<ServerProfile> profiles;
    std::vector<std::string> warnings;
};

// Versioned, UTF-8-safe text format. The caller owns the actual device storage.
std::string serialize_profiles(const std::vector<ServerProfile>& profiles);
ProfileDocument parse_profiles(const std::string& text);

} // namespace iptv360
