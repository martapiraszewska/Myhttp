#pragma once
#include <string>

namespace myhttp {

enum class HttpMethod {
    Get,
    Post,
    Delete,
    Unknown
};

enum class AuthType {
    None,
    Basic,
    Bearer
};

struct Request {
    HttpMethod method = HttpMethod::Unknown;
    std::string path;
    std::string httpVersion;

    std::string host;

    AuthType authType = AuthType::None;
    std::string authData;

    std::size_t contentLength = 0;
    std::string contentType;

    std::vector<std::byte> body;
};

}  // namespace myhttp