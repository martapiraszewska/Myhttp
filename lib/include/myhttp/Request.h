#pragma once
#include <string>
#include <vector>

namespace myhttp {

enum class HttpMethod { GET, POST, DELETE, UNKNOWN };

enum class AuthType { NONE, BASIC, BEARER };

struct Request {
    HttpMethod method = HttpMethod::UNKNOWN;
    std::string path;
    std::string httpVersion;

    std::string host;

    AuthType authType = AuthType::NONE;
    std::string authData;

    std::size_t contentLength = 0;
    std::string contentType;

    std::vector<std::byte> body;
};

}  // namespace myhttp