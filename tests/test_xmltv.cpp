#include "iptv360/xmltv.hpp"

#include <cstdlib>
#include <iostream>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}
}

int main() {
    const std::string xml =
        "<?xml version=\"1.0\"?><tv>"
        "<programme start=\"20261129100000 +0000\" stop=\"20261129110000 +0000\" channel=\"news.ca\">"
        "<title>Morning &amp; News</title><desc>Top stories &lt;live&gt;</desc></programme>"
        "<programme start=\"20261129110000 +0000\" stop=\"20261129120000 +0000\" channel=\"news.ca\">"
        "<title>Midday</title></programme>"
        "<programme start=\"20261129103000 +0000\" stop=\"20261129113000 +0000\" channel=\"sports\">"
        "<title>Sports live</title></programme>"
        "</tv>";
    const auto epg = iptv360::parse_xmltv(xml);
    require(epg.programmes.size() == 3, "three XMLTV programmes parsed");
    require(epg.programmes[0].title == "Morning & News", "XML entities decoded");
    require(epg.programmes[0].description == "Top stories <live>", "description decoded");
    const auto result = iptv360::find_now_next(epg, "news.ca", epg.programmes[0].start_utc + 1200);
    require(result.now && result.now->title == "Morning & News", "current programme selected");
    require(result.next && result.next->title == "Midday", "next programme selected");
    const auto empty = iptv360::find_now_next(epg, "missing", epg.programmes[0].start_utc);
    require(!empty.now && !empty.next, "unknown channel has no programme");
    const auto malformed = iptv360::parse_xmltv("<tv><programme channel=\"x\"><title>Bad</title></programme></tv>");
    require(malformed.programmes.empty() && !malformed.warnings.empty(), "malformed programme skipped with warning");
    std::cout << "All XMLTV tests passed.\n";
    return 0;
}
