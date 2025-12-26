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
    bool valid(const myhttp::Request& request);
private:
    std::vector<std::string> separateLines(std::string& text);
    bool parseStartLine(myhttp::Request& request, const std::string& line);
    bool handleHeaders(myhttp::Request& request, std::vector<std::string> header_lines);
    static myhttp::HttpMethod parseMethod(const std::string& method);
    void parseAuthorization(myhttp::Request& request, std::string& value);
    bool parseContentLength(myhttp::Request& request, const std::string& value);
};