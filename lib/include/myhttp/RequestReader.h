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
    static bool valid(const myhttp::Request& request);

private:
    static std::vector<std::string> separateLines(std::string& text);
    static bool parseStartLine(myhttp::Request& request,
                               const std::string& line);
    bool handleHeaders(myhttp::Request& request,
                       std::vector<std::string> header_lines);
    static myhttp::HttpMethod parseMethod(const std::string& method);
    static void parseAuthorization(myhttp::Request& request,
                                   std::string& value);
    static bool parseContentLength(myhttp::Request& request,
                                   const std::string& value);
    static std::string methodToString(const myhttp::HttpMethod& method);
};