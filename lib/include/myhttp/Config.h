#pragma once
#include <string>
#include <unordered_map>

struct ClientConfig{
    std::string directory;
    std::string auth; // basic or bearer
    std::string password;
    std::string token;
};

struct Config{
    int port;
    int max_request_size;
    int max_header_size;
    std::unordered_map<std::string, ClientConfig> clients;
    std::unordered_map<std::string, std::string> hosts;
};
