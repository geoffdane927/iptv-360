#include "iptv360/m3u.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <utility>

namespace iptv360 {
namespace {

std::string trim(std::string value) {
    const auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
    if (first == value.end()) return {};
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char c) {
        return std::isspace(c) != 0;
    }).base();
    return std::string(first, last);
}

std::string attribute(const std::string& line, const std::string& key) {
    const std::string needle = key + "=";
    std::size_t pos = 0;
    while ((pos = line.find(needle, pos)) != std::string::npos) {
        if (pos != 0 && !std::isspace(static_cast<unsigned char>(line[pos - 1]))) {
            pos += needle.size();
            continue;
        }
        pos += needle.size();
        if (pos < line.size() && line[pos] == '"') {
            const auto end = line.find('"', pos + 1);
            if (end == std::string::npos) return line.substr(pos + 1);
            return line.substr(pos + 1, end - pos - 1);
        }
        const auto end = line.find_first_of(" \t", pos);
        return line.substr(pos, end == std::string::npos ? end : end - pos);
    }
    return {};
}

std::string display_name(const std::string& line) {
    const auto comma = line.find(',');
    return comma == std::string::npos ? std::string{} : trim(line.substr(comma + 1));
}

} // namespace

Playlist parse_m3u(const std::string& text) {
    Playlist result;
    std::istringstream input(text);
    std::string line;
    Channel pending;
    bool has_pending = false;
    bool saw_header = false;
    std::size_t line_number = 0;

    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line_number == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        line = trim(std::move(line));
        if (line.empty()) continue;

        if (line.rfind("#EXTM3U", 0) == 0) {
            saw_header = true;
            result.name = attribute(line, "name");
            continue;
        }

        if (line.rfind("#EXTINF:", 0) == 0) {
            if (has_pending) {
                result.warnings.emplace_back("Line " + std::to_string(line_number) +
                                             ": previous channel had no stream URL; skipped.");
            }
            pending = {};
            pending.name = display_name(line);
            pending.tvg_id = attribute(line, "tvg-id");
            pending.tvg_name = attribute(line, "tvg-name");
            pending.tvg_logo = attribute(line, "tvg-logo");
            pending.group_title = attribute(line, "group-title");
            pending.user_agent = attribute(line, "http-user-agent");
            has_pending = true;
            continue;
        }

        if (line[0] == '#') continue;

        if (has_pending) {
            pending.url = line;
            if (pending.name.empty()) pending.name = pending.tvg_name;
            if (pending.name.empty()) pending.name = pending.url;
            result.channels.push_back(std::move(pending));
            pending = {};
            has_pending = false;
        } else {
            result.warnings.emplace_back("Line " + std::to_string(line_number) +
                                         ": stream URL without preceding EXTINF; ignored.");
        }
    }

    if (has_pending) {
        result.warnings.emplace_back("Final channel entry has no stream URL; skipped.");
    }
    if (!saw_header) {
        result.warnings.emplace_back("Missing #EXTM3U header; attempted best-effort parsing.");
    }
    return result;
}

} // namespace iptv360
