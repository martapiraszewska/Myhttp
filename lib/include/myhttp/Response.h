#pragma once
#include <string>
#include <unordered_map>

namespace myhttp {

enum class HttpStatusCode {
    Ok = 200,
    BadRequest = 400,
    Unauthorized = 401,
    NotFound = 404,
    MethodNotAllowed = 405,
    LengthRequired = 411,
    PayloadTooLarge = 413,
    InternalServerError = 500
};

constexpr const char* parseStatusCode(HttpStatusCode code) {
    switch (code) {
        case HttpStatusCode::Ok:
            return "OK";
        case HttpStatusCode::BadRequest:
            return "Bad Request";
        case HttpStatusCode::Unauthorized:
            return "Unauthorized";
        case HttpStatusCode::NotFound:
            return "Not Found";
        case HttpStatusCode::MethodNotAllowed:
            return "Method Not Allowed";
        case HttpStatusCode::LengthRequired:
            return "Length Required";
        case HttpStatusCode::PayloadTooLarge:
            return "Payload Too Large";
        case HttpStatusCode::InternalServerError:
            return "Internal Server Error";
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