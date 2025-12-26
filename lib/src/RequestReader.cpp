#include "myhttp/RequestReader.h"
#include <charconv>
#include <string>
#include <limits>
#include <vector>
#include <sstream>


std::optional<myhttp::Request> RequestReader::read(const std::span<const std::byte>& raw_request) {
    myhttp::Request request;

    std::string request_text(
        reinterpret_cast<const char*>(raw_request.data()),
        raw_request.size()
    );

    std::string separator = "\r\n\r\n";
    auto pos = request_text.find(separator);
    if (pos == std::string::npos) {
        return std::nullopt;
    }
    bool is_body = false;
    if (pos + separator.length() == request_text.size()) {
        is_body = true;
    }
    std::vector<std::string> lines;
    if (is_body) {
        std::string headers = request_text.substr(0, pos);
        lines = this->separateLines(headers);
        request_text.erase(0, pos + separator.length());
        std::string body = request_text;
        request.body = body;
    }
    else {
        lines = this->separateLines(request_text);
    }

    const std::string& line = lines[0];
    if (!this->parseStartLine(request, line)) {
        return std::nullopt;
    }

    for (size_t i = 1; i < lines.size(); ++i) {
        const std::string& line = lines[i];

        auto pos = line.find(' ');
        if (pos == std::string::npos)
            continue;

        std::string header_name = line.substr(0, pos);
        std::string header_value = line.substr(pos + 1);

        if (header_name == "Host:") {
            request.host = header_value;
        }
        else if (header_name == "Authorization:") {
            parseAuthorization(request, header_value);
        }
        else if (header_name == "Content-Length:") {
            if (!this->parseContentLength(request, header_value)) {
                return std::nullopt;
            }
        }
        else if (header_name == "Content-Type:") {
            request.contentType = header_value;
        }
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
    if (method == "GET")    return myhttp::HttpMethod::Get;
    if (method == "POST")   return myhttp::HttpMethod::Post;
    if (method == "DELETE") return myhttp::HttpMethod::Delete;
    return myhttp::HttpMethod::Unknown;
}

bool RequestReader::parseStartLine(myhttp::Request& request, const std::string& line) {
    std::istringstream iss(line);

    std::string methodStr;
    std::string path;
    std::string version;

    if (!(iss >> methodStr >> path >> version)) {
        return false;
    }

    request.method = RequestReader::parseMethod(methodStr);
    request.path = path;
    request.httpVersion = version;

    return request.method != myhttp::HttpMethod::Unknown;
}

void RequestReader::parseAuthorization(myhttp::Request& request, const std::string& value) {
    auto pos = value.find(' ');
    if (pos == std::string::npos)
        return;

    std::string type = value.substr(0, pos);
    std::string data = value.substr(pos + 1);

    if (type == "Basic") {
        request.authType = myhttp::AuthType::Basic;
    }
    else if (type == "Bearer") {
        request.authType = myhttp::AuthType::Bearer;
    }
    else {
        request.authType = myhttp::AuthType::None;
        return;
    }

    request.authData = data;
}

bool RequestReader::parseContentLength(myhttp::Request& request, const std::string& value) {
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

    request.contentLength = length;
    return true;
}
