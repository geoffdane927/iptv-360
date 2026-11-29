#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace iptv360 {

struct Programme {
    std::string channel_id;
    std::string title;
    std::string description;
    std::string start_text;
    std::string stop_text;
    std::int64_t start_utc = 0;
    std::int64_t stop_utc = 0;
};

struct EpgDocument {
    std::vector<Programme> programmes;
    std::vector<std::string> warnings;
};

struct NowNext {
    const Programme* now = nullptr;
    const Programme* next = nullptr;
};

// Parses the common XMLTV <programme> subset. Timestamps are normalized to UTC.
EpgDocument parse_xmltv(const std::string& xml);
NowNext find_now_next(const EpgDocument& epg, const std::string& channel_id,
                      std::int64_t now_utc);

} // namespace iptv360
