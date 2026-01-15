#pragma once
#include <optional>
#include <span>
#include <vector>

#include "Request.h"
namespace myhttp {

class RequestReader {
public:
    RequestReader() = default;
    ReadResultData read(std::string_view raw_request) noexcept;

private:
    Request request_;
    bool parseHeaders(std::string_view headers_text) noexcept;
    static std::vector<std::string> separateLines(std::string_view text) noexcept;
    bool parseStartLine(std::string_view line) noexcept;
    bool handleHeaders(std::vector<std::string> header_lines) noexcept;
    static HttpMethod parseMethod(std::string_view method) noexcept;
    std::optional<std::size_t> getContentLength() noexcept;
    static std::string methodToString(HttpMethod method) noexcept;
};

}  // namespace myhttp