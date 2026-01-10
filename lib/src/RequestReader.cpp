#include "myhttp/RequestReader.h"

#include <charconv>
#include <cstring>
#include <sstream>

myhttp::ReadResultData RequestReader::read(
    std::span<char const> const raw_request) {
    myhttp::ReadResultData result = myhttp::ReadResultData{};

    this->buffer_.append(raw_request.begin(), raw_request.end());

    static constexpr std::string_view separator = "\r\n\r\n";
    auto pos = this->buffer_.find(separator);
    if (pos == std::string::npos) {
        result.status = myhttp::ReadResultStatus::KEEP_READING;
        return result;
    }

    std::string headers_text = this->buffer_.substr(0, pos);

    if (!this->headers_parsed_) {
        if (!this->parseHeaders(headers_text)) {
            result.status = myhttp::ReadResultStatus::BAD_REQUEST;
            result.errorMsg = "Invalid headers";
            this->reset();

            return result;
        }
        this->headers_parsed_ = true;
    }

    if (this->request_.method != myhttp::HttpMethod::POST) {
        result.status = myhttp::ReadResultStatus::COMPLETE;
        result.request = this->request_;
        this->reset();

        return result;
    }

    bool has_body = (pos + separator.length() < this->buffer_.size());

    if (!has_body) {
        result.status = myhttp::ReadResultStatus::KEEP_READING;
        return result;
    }

    std::string body_text = this->buffer_.substr(pos + separator.length());
    this->request_.body = body_text;

    auto content_length_opt = this->getContentLength();

    if (!content_length_opt) {
        result.status = myhttp::ReadResultStatus::BAD_REQUEST;
        result.errorMsg = "Invalid content length";
        this->reset();

        return result;
    }

    std::size_t content_length = *content_length_opt;

    if (this->request_.body.size() < content_length) {
        result.status = myhttp::ReadResultStatus::KEEP_READING;
        this->reset();
        return result;
    }

    result.status = myhttp::ReadResultStatus::COMPLETE;
    result.request = this->request_;
    this->reset();

    return result;
}

bool RequestReader::parseHeaders(std::string const& headers_text) {
    auto lines = separateLines(headers_text);
    if (lines.empty()) {
        return false;
    }

    if (!parseStartLine(lines[0])) {
        return false;
    }

    for (size_t i = 1; i < lines.size(); ++i) {
        std::string const& line = lines[i];

        auto pos = line.find(':');
        if (pos == std::string::npos) {
            continue;
        }

        std::string header_name = line.substr(0, pos);
        std::string header_value = line.substr(pos + 1);

        if (!header_value.empty() && header_value[0] == ' ') {
            header_value.erase(0, 1);
        }

        this->request_.headers.insert({header_name, header_value});
    }

    return true;
}

std::vector<std::string> RequestReader::separateLines(std::string const& text) {
    std::vector<std::string> lines;
    std::size_t start = 0;

    while (true) {
        std::size_t pos = text.find("\r\n", start);

        if (pos == std::string::npos) {
            lines.push_back(text.substr(start));
            break;
        }

        lines.push_back(text.substr(start, pos - start));
        start = pos + 2;
    }

    return lines;
}

myhttp::HttpMethod RequestReader::parseMethod(std::string const& method) {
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

bool RequestReader::parseStartLine(std::string const& line) {
    std::istringstream iss(line);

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

std::optional<std::size_t> RequestReader::getContentLength() {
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

std::string RequestReader::methodToString(myhttp::HttpMethod const& method) {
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

void RequestReader::reset() {
    this->buffer_.clear();
    this->headers_parsed_ = false;
    this->request_ = {};
}