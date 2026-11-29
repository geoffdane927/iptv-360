#pragma once

#include <string>
#include <vector>

namespace iptv360 {

struct Favorite {
    std::string profile_id;
    std::string channel_url;
    std::string channel_name;
};

std::string serialize_favorites(const std::vector<Favorite>& favorites);
std::vector<Favorite> parse_favorites(const std::string& text);

} // namespace iptv360
