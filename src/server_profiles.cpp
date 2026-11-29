#include "iptv360/server_profiles.hpp"

#include <set>
#include <sstream>
#include <utility>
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
        else {
            out.push_back('%');
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 15]);
        }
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
        if (value[i] != '%') {
            out.push_back(value[i]);
            continue;
        }
        if (i + 2 >= value.size()) return false;
        const int hi = hex_value(value[i + 1]);
        const int lo = hex_value(value[i + 2]);
        if (hi < 0 || lo < 0) return false;
        out.push_back(static_cast<char>((hi << 4) | lo));
        i += 2;
    }
    return true;
}

std::vector<std::string> split_tabs(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    for (;;) {
        const auto end = line.find('\\t', start);
        fields.push_back(line.substr(start, end == std::string::npos ? end : end - start));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return fields;
}

} // namespace

std::string serialize_profiles(const std::vector<ServerProfile>& profiles) {
    std::ostringstream out;
    out << "IPTV360-PROFILES\\t1\\n";
    for (const auto& profile : profiles) {
        out << "P\\t" << encode(profile.id) << '\\t' << encode(profile.name) << '\\t'
            << encode(profile.playlist_url) << '\\t' << encode(profile.epg_url) << '\\n';
    }
    return out.str();
}

ProfileDocument parse_profiles(const std::string& text) {
    ProfileDocument result;
    std::istringstream input(text);
    std::string line;
    std::size_t line_number = 0;
    bool header_seen = false;
    std::set<std::string> ids;

    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\\r') line.pop_back();
        if (line.empty()) continue;
        const auto fields = split_tabs(line);
        if (!header_seen) {
            if (fields.size() != 2 || fields[0] != "IPTV360-PROFILES" || fields[1] != "1") {
                result.warnings.emplace_back("Unsupported or missing profile file header.");
                return result;
            }
            header_seen = true;
            continue;
        }
        if (fields.size() != 5 || fields[0] != "P") {
            result.warnings.emplace_back("Line " + std::to_string(line_number) + ": malformed profile row; skipped.");
            continue;
        }
        ServerProfile profile;
        if (!decode(fields[1], profile.id) || !decode(fields[2], profile.name) ||
            !decode(fields[3], profile.playlist_url) || !decode(fields[4], profile.epg_url)) {
            result.warnings.emplace_back("Line " + std::to_string(line_number) + ": invalid percent encoding; skipped.");
            continue;
        }
        if (profile.id.empty() || profile.name.empty() || profile.playlist_url.empty()) {
            result.warnings.emplace_back("Line " + std::to_string(line_number) + ": profile is missing a required field; skipped.");
            continue;
        }
        if (!ids.insert(profile.id).second) {
            result.warnings.emplace_back("Line " + std::to_string(line_number) + ": duplicate profile ID; skipped.");
            continue;
        }
        result.profiles.push_back(std::move(profile));
    }

    if (!header_seen) result.warnings.emplace_back("Profile file is empty.");
    return result;
}

} // namespace iptv360
