#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace myhttp {

constexpr int DEFAULT_MAX_REQUEST_SIZE = 1 * 1024 * 1024;  // 1 MB
constexpr int DEFAULT_MAX_HEADER_SIZE = 8 * 1024;          // 8 KB

struct Auth {
    std::string type;
    std::string user;
    std::string password;
    std::string token;
};

struct Mount {
    std::string location;
    std::string root;
};

struct HostConfig {
    Auth auth;
    std::vector<Mount> mounts;
};

struct Config {
    int port;
    int max_request_size;
    int max_header_size;
    std::unordered_map<std::string, HostConfig> hosts;
};
}  // namespace myhttp