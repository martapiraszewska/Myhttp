#include "myhttp/RequestReader.h"

#include <charconv>
#include <cstring>
#include <limits>
#include <sstream>

namespace myhttp {

ReadResultData RequestReader::read(std::string_view raw_request) noexcept {
    ReadResultData result = ReadResultData{};

    static constexpr std::string_view separator = "\r\n\r\n";
    const auto pos = raw_request.find(separator);
    if (pos == std::string::npos) {
        result.status = ReadResultStatus::KEEP_READING;
        return result;
    }

    std::string_view headers_text = raw_request.substr(0, pos);

    if (!this->parseHeaders(headers_text)) {
        result.status = ReadResultStatus::BAD_REQUEST;
        result.errorMsg = "Invalid headers";
        this->request_ = {};

        return result;
    }

    if (this->request_.method != HttpMethod::POST) {
        result.status = ReadResultStatus::COMPLETE;
        result.request = this->request_;
        this->request_ = {};

        return result;
    }

    const bool has_body = (pos + separator.length() < raw_request.size());

    if (!has_body) {
        result.status = ReadResultStatus::KEEP_READING;
        return result;
    }

    std::string_view body_text = raw_request.substr(pos + separator.length());
    this->request_.body = body_text;

    const auto content_length_opt = this->getContentLength();

    if (!content_length_opt) {
        result.status = ReadResultStatus::BAD_REQUEST;
        result.errorMsg = "Invalid content length";
        this->request_ = {};

        return result;
    }

    const std::size_t content_length = *content_length_opt;

    if (this->request_.body.size() < content_length) {
        result.status = ReadResultStatus::KEEP_READING;
        return result;
    }

    this->request_.body = this->request_.body.substr(0, content_length);

    result.status = ReadResultStatus::COMPLETE;
    result.request = this->request_;
    this->request_ = {};

    return result;
}

bool RequestReader::parseHeaders(std::string_view headers_text) noexcept {
    const auto lines = RequestReader::separateLines(headers_text);
    if (lines.empty()) {
        return false;
    }

    if (!parseStartLine(lines[0])) {
        return false;
    }

    for (size_t i = 1; i < lines.size(); ++i) {
        const std::string& line = lines[i];

        const auto pos = line.find(':');
        if (pos == std::string::npos) {
            continue;
        }

        const std::string header_name = line.substr(0, pos);
        std::string header_value = line.substr(pos + 1);

        if (!header_value.empty() && header_value[0] == ' ') {
            header_value.erase(0, 1);
        }

        this->request_.headers.insert({header_name, header_value});
    }

    return true;
}

std::vector<std::string> RequestReader::separateLines(
    std::string_view text) noexcept {
    std::vector<std::string> lines;
    std::size_t start = 0;

    while (true) {
        const std::size_t pos = text.find("\r\n", start);

        if (pos == std::string::npos) {
            lines.emplace_back(std::string(text.substr(start)));
            break;
        }

        lines.emplace_back(std::string(text.substr(start, pos - start)));
        start = pos + 2;
    }

    return lines;
}

HttpMethod RequestReader::parseMethod(std::string_view method) noexcept {
    if (method == "GET") {
        return HttpMethod::GET;
    }
    if (method == "POST") {
        return HttpMethod::POST;
    }
    if (method == "DELETE") {
        return HttpMethod::DELETE;
    }
    return HttpMethod::UNKNOWN;
}

bool RequestReader::parseStartLine(std::string_view line) noexcept {
    std::istringstream iss{std::string(line)};

    std::string method_str;
    std::string path;
    std::string version;

    if (!(iss >> method_str >> path >> version)) {
        return false;
    }
    this->request_.method = RequestReader::parseMethod(method_str);
    this->request_.path = path;
    this->request_.httpVersion = version;

    return true;
}

std::optional<std::size_t> RequestReader::getContentLength() noexcept {
    auto iter = request_.headers.find("Content-Length");
    if (iter == request_.headers.end()) {
        return std::nullopt;
    }
    std::size_t length = 0;
    std::string_view value_view{iter->second};

    auto [ptr, ec] = std::from_chars(
        value_view.data(), value_view.data() + value_view.size(), length);

    if (ec != std::errc{} || ptr != value_view.data() + value_view.size()) {
        return std::nullopt;
    }

    return length;
}

std::string RequestReader::methodToString(HttpMethod method) noexcept {
    switch (method) {
        case HttpMethod::GET:
            return "GET";
        case HttpMethod::POST:
            return "POST";
        case HttpMethod::DELETE:
            return "DELETE";
        default:
            return "UNKNOWN";
    }
}

}  // namespace myhttp