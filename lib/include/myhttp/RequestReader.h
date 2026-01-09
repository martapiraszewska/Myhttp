#pragma once
#include <optional>
#include <span>
#include <vector>

#include "Request.h"

class RequestReader {
public:
    RequestReader() = default;
    myhttp::ReadResultData read(const std::span<const char> raw_request);

private:
    std::string buffer_;
    myhttp::Request request_;
    bool headers_parsed_ = false;
    bool parseHeaders(const std::string& headers_text);
    static std::vector<std::string> separateLines(const std::string& text);
    bool parseStartLine(const std::string& line);
    bool handleHeaders(std::vector<std::string> header_lines);
    static myhttp::HttpMethod parseMethod(const std::string& method);
    std::optional<std::size_t> getContentLength();
    static std::string methodToString(const myhttp::HttpMethod& method);
    void reset();
};