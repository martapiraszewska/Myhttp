#pragma once
#include <string>
#include <unordered_map>

namespace myhttp {

constexpr int DEFAULT_MAX_REQUEST_SIZE = 1 * 1024 * 1024;  // 1 MB
constexpr int DEFAULT_MAX_HEADER_SIZE = 8 * 1024;          // 8 KB

struct ClientConfig {
    std::string directory;
    std::string auth;
    std::string password;
    std::string token;
};

struct Config {
    int port;
    int max_request_size;
    int max_header_size;
    std::unordered_map<std::string, ClientConfig> clients;
    std::unordered_map<std::string, std::string> hosts;
};
}  // namespace myhttp