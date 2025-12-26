#include "myhttp/RequestReader.h"
#include <charconv>
#include <limits>
#include <vector>
#include <sstream>
#include <cstring>


std::optional<myhttp::Request> RequestReader::read(const std::span<const std::byte>& raw_request) {
    myhttp::Request request;
    this->request = request;

    std::string request_text(
        reinterpret_cast<const char*>(raw_request.data()),
        raw_request.size()
    );

    std::string separator = "\r\n\r\n";
    auto pos = request_text.find(separator);
    if (pos == std::string::npos) {
        return std::nullopt;
    }

    std::string headers_text = request_text.substr(0, pos);
    auto lines = separateLines(headers_text);

    if (!handleHeaders(lines)) {
        return std::nullopt;
    }

    bool has_body = (pos + separator.length() < request_text.size());

    if (has_body) {
        std::size_t body_start = pos + separator.size();
        std::size_t body_size = request_text.size() - body_start;
    
        this->request.body.resize(body_size);
        std::memcpy(
            this->request.body.data(),
            raw_request.data() + body_start,
            body_size
        );
    }

    return this->request;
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
    if (method == "GET")    return myhttp::HttpMethod::Get;
    if (method == "POST")   return myhttp::HttpMethod::Post;
    if (method == "DELETE") return myhttp::HttpMethod::Delete;
    return myhttp::HttpMethod::Unknown;
}

bool RequestReader::parseStartLine(const std::string& line) {
    std::istringstream iss(line);

    std::string methodStr;
    std::string path;
    std::string version;

    if (!(iss >> methodStr >> path >> version)) {
        return false;
    }

    this->request.method = RequestReader::parseMethod(methodStr);
    this->request.path = path;
    this->request.httpVersion = version;

    return true;
}

bool RequestReader::handleHeaders(std::vector<std::string> header_lines) {
    const std::string& line = header_lines[0];
    if (!this->parseStartLine(line)) {
        return false;
    }

    for (size_t i = 1; i < header_lines.size(); ++i) {
        const std::string& line = header_lines[i];

        auto pos = line.find(' ');
        if (pos == std::string::npos)
            continue;

        std::string header_name = line.substr(0, pos);
        std::string header_value = line.substr(pos + 1);

        if (header_name == "Host:") {
            request.host = header_value;
        }
        else if (header_name == "Authorization:") {
            parseAuthorization(header_value);
        }
        else if (header_name == "Content-Length:") {
            if (!this->parseContentLength(header_value)) {
                return false;
            }
        }
        else if (header_name == "Content-Type:") {
            request.contentType = header_value;
        }
    }

    return true;
}

void RequestReader::parseAuthorization(const std::string& value) {
    auto pos = value.find(' ');
    if (pos == std::string::npos)
        return;

    std::string type = value.substr(0, pos);
    std::string data = value.substr(pos + 1);

    if (type == "Basic") {
        this->request.authType = myhttp::AuthType::Basic;
    }
    else if (type == "Bearer") {
        this->request.authType = myhttp::AuthType::Bearer;
    }
    else {
        this->request.authType = myhttp::AuthType::None;
        return;
    }

    this->request.authData = data;
}

bool RequestReader::parseContentLength(const std::string& value) {
    std::size_t length = 0;

    const char* begin = value.data();
    const char* end   = value.data() + value.size();

    auto [ptr, ec] = std::from_chars(begin, end, length);

    if (ec != std::errc{}) {
        return false;
    }

    if (ptr != end) {
        return false;
    }

    this->request.contentLength = length;
    return true;
}

bool RequestReader::valid() {
    if (request.path.empty())
        return false;

    if (request.httpVersion.empty())
        return false;

    if (request.authType != myhttp::AuthType::None &&
        request.authData.empty())
        return false;

    if (request.method == myhttp::HttpMethod::Post &&
        request.contentLength == 0)
        return false;

    return true;
}
