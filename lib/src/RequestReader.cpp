#include "myhttp/RequestReader.h"

#include <charconv>
#include <cstring>
#include <limits>
#include <sstream>

#include "spdlog/spdlog.h"

std::optional<myhttp::Request> RequestReader::read(
    const std::span<const std::byte>& raw_request) {
    myhttp::Request request;

    std::string request_text;
    request_text.reserve(raw_request.size());

    for (std::byte byte : raw_request) {
        request_text.push_back(static_cast<char>(byte));
    }

    std::string separator = "\r\n\r\n";
    auto pos = request_text.find(separator);
    if (pos == std::string::npos) {
        spdlog::warn(
            "RequestReader: Invalid HTTP request: missing header-body "
            "separator (\\r\\n\\r\\n)");
        return std::nullopt;
    }

    std::string headers_text = request_text.substr(0, pos);
    auto lines = separateLines(headers_text);

    if (!handleHeaders(request, lines)) {
        return std::nullopt;
    }

    bool has_body = (pos + separator.length() < request_text.size());

    if (has_body) {
        std::size_t body_start = pos + separator.size();
        std::size_t body_size = request_text.size() - body_start;

        request.body.resize(body_size);
        std::memcpy(request.body.data(), raw_request.data() + body_start,
                    body_size);
    }

    return request;
}

std::vector<std::string> RequestReader::separateLines(std::string& text) {
    std::string separator = "\r\n";
    std::vector<std::string> request_lines;
    auto pos = text.find(separator);
    while (pos != std::string::npos) {
        request_lines.push_back(text.substr(0, pos));
        text.erase(0, pos + separator.length());
        pos = text.find(separator);
    }
    request_lines.push_back(text);
    return request_lines;
}

myhttp::HttpMethod RequestReader::parseMethod(const std::string& method) {
    if (method == "GET") {
        return myhttp::HttpMethod::GET;
    }
    if (method == "POST") {
        return myhttp::HttpMethod::POST;
    }
    if (method == "DELETE") {
        return myhttp::HttpMethod::DELETE;
    }
    return myhttp::HttpMethod::UNKNOWN;
}

bool RequestReader::parseStartLine(myhttp::Request& request,
                                   const std::string& line) {
    std::istringstream iss(line);

    std::string method_str;
    std::string path;
    std::string version;

    if (!(iss >> method_str >> path >> version)) {
        return false;
    }

    request.method = RequestReader::parseMethod(method_str);
    request.path = path;
    request.httpVersion = version;

    return true;
}

bool RequestReader::handleHeaders(myhttp::Request& request,
                                  std::vector<std::string> header_lines) {
    const std::string& line = header_lines[0];
    if (!this->parseStartLine(request, line)) {
        spdlog::warn("RequestReader: Invalid HTTP start line: '{}'", line);
        return false;
    }

    for (size_t i = 1; i < header_lines.size(); ++i) {
        const std::string& line = header_lines[i];

        auto pos = line.find(' ');
        if (pos == std::string::npos) {
            continue;
        }

        std::string header_name = line.substr(0, pos);
        std::string header_value = line.substr(pos + 1);

        if (header_name == "Host:") {
            request.host = header_value;
        } else if (header_name == "Authorization:") {
            parseAuthorization(request, header_value);
        } else if (header_name == "Content-Length:") {
            if (!RequestReader::parseContentLength(request, header_value)) {
                spdlog::warn(
                    "RequestReader: Invalid Content-Length value: '{}' - "
                    "method={}, path={}",
                    header_value, RequestReader::methodToString(request.method),
                    request.path);
                return false;
            }
        } else if (header_name == "Content-Type:") {
            request.contentType = header_value;
        }
    }

    return true;
}

void RequestReader::parseAuthorization(myhttp::Request& request,
                                       std::string& value) {
    auto pos = value.find(' ');
    if (pos == std::string::npos) {
        return;
    }

    std::string type = value.substr(0, pos);
    std::string data = value.substr(pos + 1);

    if (type == "Basic") {
        request.authType = myhttp::AuthType::BASIC;
    } else if (type == "Bearer") {
        request.authType = myhttp::AuthType::BEARER;
    } else {
        request.authType = myhttp::AuthType::NONE;
        return;
    }

    request.authData = data;
}

bool RequestReader::parseContentLength(myhttp::Request& request,
                                       const std::string& value) {
    std::size_t length = 0;
    std::string_view value_view{value};

    auto [ptr, ec] = std::from_chars(
        value_view.data(), value_view.data() + value_view.size(), length);

    if (ec != std::errc{} || ptr != value_view.data() + value_view.size()) {
        return false;
    }

    request.contentLength = length;
    return true;
}

bool RequestReader::valid(const myhttp::Request& request) {
    if (request.path.empty()) {
        spdlog::warn("RequestReader: Invalid request: missing path - method={}",
                     RequestReader::methodToString(request.method));
        return false;
    }

    if (request.httpVersion.empty()) {
        spdlog::warn(
            "RequestReader: Invalid request: missing HTTP version - method={}, "
            "path={}",
            RequestReader::methodToString(request.method), request.path);
        return false;
    }

    if (request.authType != myhttp::AuthType::NONE &&
        request.authData.empty()) {
        spdlog::warn(
            "RequestReader: Invalid Authorization header: missing credentials "
            "- method={}, path={}",
            RequestReader::methodToString(request.method), request.path);
        return false;
    }

    return true;
}

std::string RequestReader::methodToString(const myhttp::HttpMethod& method) {
    switch (method) {
        case myhttp::HttpMethod::GET:
            return "GET";
        case myhttp::HttpMethod::POST:
            return "POST";
        case myhttp::HttpMethod::DELETE:
            return "DELETE";
        default:
            return "UNKNOWN";
    }
}