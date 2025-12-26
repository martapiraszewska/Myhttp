#pragma once
#include <optional>
#include <span>
#include <vector>

#include "Request.h"

class RequestReader {
public:
    RequestReader() = default;
    std::optional<myhttp::Request> read(
        const std::span<const std::byte>& raw_request);
    bool valid();
private:
    myhttp::Request request;
    std::vector<std::string> separateLines(std::string& text);
    bool parseStartLine(const std::string& line);
    bool handleHeaders(std::vector<std::string> header_lines);
    static myhttp::HttpMethod parseMethod(const std::string& method);
    void parseAuthorization(const std::string& value);
    bool parseContentLength(const std::string& value);
};