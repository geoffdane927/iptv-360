#include "iptv360/favorites.hpp"

#include <set>
#include <sstream>
#include <utility>

namespace iptv360 {
namespace {
bool safe(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~';
}
std::string encode(const std::string& value) {
    static const char hex[] = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : value) {
        if (safe(c)) out.push_back(static_cast<char>(c));
        else { out.push_back('%'); out.push_back(hex[c >> 4]); out.push_back(hex[c & 15]); }
    }
    return out;
}
int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
bool decode(const std::string& value, std::string& out) {
    out.clear();
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '%') { out.push_back(value[i]); continue; }
        if (i + 2 >= value.size()) return false;
        const int hi = hex_value(value[i + 1]), lo = hex_value(value[i + 2]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<char>((hi << 4) | lo)); i += 2;
    }
    return true;
}
}
std::string serialize_favorites(const std::vector<Favorite>& favorites) {
    std::ostringstream out;
    out << "IPTV360-FAVORITES\t1\n";
    for (const auto& f : favorites)
        out << "F\t" << encode(f.profile_id) << '\t' << encode(f.channel_url)
            << '\t' << encode(f.channel_name) << '\n';
    return out.str();
}
std::vector<Favorite> parse_favorites(const std::string& text) {
    std::vector<Favorite> result;
    std::istringstream in(text);
    std::string line;
    if (!std::getline(in, line) || line != "IPTV360-FAVORITES\t1") return result;
    std::set<std::string> keys;
    while (std::getline(in, line)) {
        const auto a = line.find('\t');
        const auto b = a == std::string::npos ? a : line.find('\t', a + 1);
        const auto c = b == std::string::npos ? b : line.find('\t', b + 1);
        if (a == std::string::npos || b == std::string::npos || c == std::string::npos ||
            line.find('\t', c + 1) != std::string::npos || line.substr(0, a) != "F") continue;
        Favorite f;
        if (!decode(line.substr(a + 1, b - a - 1), f.profile_id) ||
            !decode(line.substr(b + 1, c - b - 1), f.channel_url) ||
            !decode(line.substr(c + 1), f.channel_name) ||
            f.profile_id.empty() || f.channel_url.empty()) continue;
        const std::string key = f.profile_id + "\n" + f.channel_url;
        if (keys.insert(key).second) result.push_back(std::move(f));
    }
    return result;
}
} // namespace iptv360
