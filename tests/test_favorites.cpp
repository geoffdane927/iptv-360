#include "iptv360/favorites.hpp"
#include <cstdlib>
#include <iostream>
int main() {
    std::vector<iptv360::Favorite> input = {
        {"profile 1", "https://example.com/live?a=1&b=2", "News	HD"},
        {"profile 1", "https://example.com/live?a=1&b=2", "duplicate"}
    };
    const auto output = iptv360::parse_favorites(iptv360::serialize_favorites(input));
    if (output.size() != 1 || output[0].profile_id != input[0].profile_id ||
        output[0].channel_url != input[0].channel_url ||
        output[0].channel_name != input[0].channel_name) {
        std::cerr << "Favorites serialization failed\n";
        return 1;
    }
    std::cout << "All favorites tests passed.\n";
    return 0;
}
