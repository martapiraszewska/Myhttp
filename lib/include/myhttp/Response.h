#pragma once
#include <string>
#include <unordered_map>

namespace myhttp {

enum class HttpStatusCode {
    OK = 200,
    NO_CONTENT = 204,
    BAD_REQUEST = 400,
    UNAUTHORIZED = 401,
    NOT_FOUND = 404,
    METHOD_NOT_ALLOWED = 405,
    LENGTH_REQUIRED = 411,
    CONTENT_TOO_LARGE = 413,
};

constexpr const char* parseStatusCode(HttpStatusCode code) {
    switch (code) {
        case HttpStatusCode::OK:
            return "OK";
        case HttpStatusCode::NO_CONTENT:
            return "No Content";
        case HttpStatusCode::BAD_REQUEST:
            return "Bad Request";
        case HttpStatusCode::UNAUTHORIZED:
            return "Unauthorized";
        case HttpStatusCode::NOT_FOUND:
            return "Not Found";
        case HttpStatusCode::METHOD_NOT_ALLOWED:
            return "Method Not Allowed";
        case HttpStatusCode::LENGTH_REQUIRED:
            return "Length Required";
        case HttpStatusCode::CONTENT_TOO_LARGE:
            return "Content Too Large";
        default:
            return "Unknown";
    }
}

struct Response {
    HttpStatusCode status;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
};
}  // namespace myhttp