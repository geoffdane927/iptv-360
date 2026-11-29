#include "iptv360/xmltv.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <utility>

namespace iptv360 {
namespace {

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

int digits(const std::string& value, std::size_t at, std::size_t count) {
    if (at + count > value.size()) return -1;
    int result = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const unsigned char c = static_cast<unsigned char>(value[at + i]);
        if (!std::isdigit(c)) return -1;
        result = result * 10 + (c - '0');
    }
    return result;
}

std::int64_t days_from_civil(int year, unsigned month, unsigned day) {
    year -= month <= 2;
    const int era = (year >= 0 ? year : year - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(year - era * 400);
    const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return static_cast<std::int64_t>(era) * 146097 + static_cast<int>(doe) - 719468;
}

bool parse_timestamp(const std::string& text, std::int64_t& utc) {
    if (text.size() < 14) return false;
    const int year = digits(text, 0, 4);
    const int month = digits(text, 4, 2);
    const int day = digits(text, 6, 2);
    const int hour = digits(text, 8, 2);
    const int minute = digits(text, 10, 2);
    const int second = digits(text, 12, 2);
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > 31 ||
        hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 60)
        return false;

    int offset_seconds = 0;
    std::size_t p = 14;
    while (p < text.size() && std::isspace(static_cast<unsigned char>(text[p]))) ++p;
    if (p < text.size() && (text[p] == '+' || text[p] == '-') && p + 5 < text.size()) {
        const int oh = digits(text, p + 1, 2);
        const int om = digits(text, p + 3, 2);
        if (oh < 0 || oh > 23 || om < 0 || om > 59) return false;
        offset_seconds = (oh * 60 + om) * 60;
        if (text[p] == '-') offset_seconds = -offset_seconds;
    }

    const auto days = days_from_civil(year, static_cast<unsigned>(month), static_cast<unsigned>(day));
    utc = days * 86400 + hour * 3600 + minute * 60 + second - offset_seconds;
    return true;
}

std::string decode_entities(std::string value) {
    struct Entity { const char* encoded; const char* decoded; };
    static const Entity entities[] = {
        {"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}
    };
    for (const auto& entity : entities) {
        std::size_t p = 0;
        while ((p = value.find(entity.encoded, p)) != std::string::npos) {
            value.replace(p, std::char_traits<char>::length(entity.encoded), entity.decoded);
            p += std::char_traits<char>::length(entity.decoded);
        }
    }
    return value;
}

std::string attribute(const std::string& tag, const std::string& key) {
    const std::string needle = key + "=";
    std::size_t p = 0;
    while ((p = tag.find(needle, p)) != std::string::npos) {
        if (p && !std::isspace(static_cast<unsigned char>(tag[p - 1]))) {
            p += needle.size();
            continue;
        }
        p += needle.size();
        if (p >= tag.size() || (tag[p] != '"' && tag[p] != '\'')) return {};
        const char quote = tag[p++];
        const auto end = tag.find(quote, p);
        if (end == std::string::npos) return {};
        return decode_entities(tag.substr(p, end - p));
    }
    return {};
}

std::string element_text(const std::string& body, const char* name) {
    const std::string open = std::string("<") + name;
    const auto start = body.find(open);
    if (start == std::string::npos) return {};
    const auto content = body.find('>', start + open.size());
    if (content == std::string::npos) return {};
    const std::string close = std::string("</") + name + ">";
    const auto end = body.find(close, content + 1);
    if (end == std::string::npos) return {};
    return trim(decode_entities(body.substr(content + 1, end - content - 1)));
}

} // namespace

EpgDocument parse_xmltv(const std::string& xml) {
    EpgDocument result;
    std::size_t pos = 0;
    std::size_t row = 0;
    while ((pos = xml.find("<programme", pos)) != std::string::npos) {
        const std::size_t name_end = pos + 10;
        if (name_end < xml.size() && !std::isspace(static_cast<unsigned char>(xml[name_end])) &&
            xml[name_end] != '>' && xml[name_end] != '/') {
            pos = name_end;
            continue;
        }
        const auto tag_end = xml.find('>', pos);
        if (tag_end == std::string::npos) {
            result.warnings.emplace_back("Truncated programme opening tag.");
            break;
        }
        const auto close = xml.find("</programme>", tag_end + 1);
        if (close == std::string::npos) {
            result.warnings.emplace_back("Programme entry has no closing tag.");
            break;
        }
        ++row;
        const std::string tag = xml.substr(pos, tag_end - pos + 1);
        const std::string body = xml.substr(tag_end + 1, close - tag_end - 1);
        Programme programme;
        programme.channel_id = attribute(tag, "channel");
        programme.start_text = attribute(tag, "start");
        programme.stop_text = attribute(tag, "stop");
        programme.title = element_text(body, "title");
        programme.description = element_text(body, "desc");

        if (programme.channel_id.empty() || programme.title.empty() ||
            !parse_timestamp(programme.start_text, programme.start_utc) ||
            !parse_timestamp(programme.stop_text, programme.stop_utc) ||
            programme.stop_utc <= programme.start_utc) {
            result.warnings.emplace_back("Programme " + std::to_string(row) +
                                         " has missing or invalid channel/time/title data; skipped.");
        } else {
            result.programmes.push_back(std::move(programme));
        }
        pos = close + 12;
    }
    return result;
}

NowNext find_now_next(const EpgDocument& epg, const std::string& channel_id,
                      std::int64_t now_utc) {
    NowNext result;
    for (const auto& programme : epg.programmes) {
        if (programme.channel_id != channel_id) continue;
        if (programme.start_utc <= now_utc && now_utc < programme.stop_utc) {
            if (!result.now || programme.start_utc > result.now->start_utc)
                result.now = &programme;
        } else if (programme.start_utc >= now_utc) {
            if (!result.next || programme.start_utc < result.next->start_utc)
                result.next = &programme;
        }
    }
    return result;
}

} // namespace iptv360
