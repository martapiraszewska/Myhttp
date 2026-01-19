#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace myhttp {

enum class ReadResultStatus : std::uint8_t {
    KEEP_READING,
    COMPLETE,
    BAD_REQUEST
};

enum class HttpMethod : std::uint8_t { GET, POST, DELETE, UNKNOWN };

struct Request {
    HttpMethod method = HttpMethod::UNKNOWN;
    std::string path;
    std::string httpVersion;

    std::unordered_map<std::string, std::string> headers;

    std::string body;
};

struct ReadResultData {
    ReadResultStatus status;
    std::optional<Request> request;
    std::string errorMsg;
};

}  // namespace myhttp