#pragma once

#include <cstddef>
#include <string>

namespace iptv360::xbox360 {

struct HttpResult {
    bool ok = false;
    long status_code = 0;
    std::string body;
    std::string error;
};

// Bounded HTTP(S) GET. The caller controls the maximum body size to protect
// the console's limited memory when a playlist URL returns an unexpected file.
HttpResult http_get(const std::string& url, std::size_t max_bytes,
                    long timeout_seconds = 45);

} // namespace iptv360::xbox360
