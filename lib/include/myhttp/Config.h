#pragma once
#include <string>
#include <unordered_map>
#include <vector>

namespace myhttp {

constexpr int DEFAULT_MAX_REQUEST_SIZE = 1 * 1024 * 1024;  // 1 MB
constexpr int DEFAULT_MAX_HEADER_SIZE = 8 * 1024;          // 8 KB

struct JwtConfig {
    std::string secret;
    std::string algorithm;
    bool verify_exp = true;
};

struct Auth {
    std::string type;
    std::string user;
    std::string password;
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
    JwtConfig jwt_config;
    std::unordered_map<std::string, HostConfig> hosts;
};
}  // namespace myhttp