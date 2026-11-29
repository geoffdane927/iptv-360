#include "http_client.hpp"

#include <curl/curl.h>

#include <cstdio>
#include <string>
#include <utility>

namespace iptv360::xbox360 {
namespace {

struct Transfer {
    std::string body;
    std::size_t limit = 0;
    bool exceeded = false;
};

size_t write_body(char* data, size_t size, size_t count, void* opaque) {
    auto* transfer = static_cast<Transfer*>(opaque);
    const std::size_t bytes = size * count;
    if (bytes > transfer->limit - transfer->body.size()) {
        transfer->exceeded = true;
        return 0;
    }
    transfer->body.append(data, bytes);
    return bytes;
}

} // namespace

HttpResult http_get(const std::string& url, std::size_t max_bytes, long timeout_seconds) {
    HttpResult result;
    if (url.rfind("http://", 0) != 0 && url.rfind("https://", 0) != 0) {
        result.error = "Only HTTP and HTTPS URLs are supported.";
        return result;
    }
    static const CURLcode global_status = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (global_status != CURLE_OK) {
        result.error = "curl global initialization failed.";
        return result;
    }

    CURL* curl = curl_easy_init();
    if (!curl) {
        result.error = "Could not create HTTP request.";
        return result;
    }
    Transfer transfer;
    transfer.limit = max_bytes;
    char error_buffer[CURL_ERROR_SIZE] = {};
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_body);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &transfer);
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, error_buffer);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout_seconds);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "IPTV-360/0.1");
    curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "identity");
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(curl, CURLOPT_CAINFO, "game:\\cacert.pem");
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, "http,https");

    const CURLcode code = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &result.status_code);
    result.body = std::move(transfer.body);
    if (code == CURLE_OK && result.status_code >= 200 && result.status_code < 300) {
        result.ok = true;
    } else if (transfer.exceeded) {
        result.error = "The response exceeded the configured size limit.";
    } else if (code != CURLE_OK) {
        result.error = error_buffer[0] ? error_buffer : curl_easy_strerror(code);
    } else {
        result.error = "HTTP server returned status " + std::to_string(result.status_code) + ".";
    }
    curl_easy_cleanup(curl);
    return result;
}

} // namespace iptv360::xbox360
