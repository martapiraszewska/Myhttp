#pragma once
#include <optional>
#include <string>
#include <unordered_map>

namespace myhttp {

enum class ReadResultStatus { KEEP_READING, COMPLETE, BAD_REQUEST };

enum class HttpMethod { GET, POST, DELETE, UNKNOWN };

struct Request {
    HttpMethod method = HttpMethod::UNKNOWN;
    std::string path;
    std::string httpVersion;

    std::unordered_map<std::string, std::string> headers;

    std::string body;
};

struct ReadResultData {
    myhttp::ReadResultStatus status;
    std::optional<myhttp::Request> request;
    std::string errorMsg;
};

}  // namespace myhttp