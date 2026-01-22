#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

#include "myhttp/Authenticator.h"
#include "myhttp/Config.h"
#include "myhttp/ConfigReader.h"
#include "myhttp/HTTPServer.hpp"
#include "myhttp/Router.h"

// This doesn't look great but I don't know how to handle sigint better
myhttp::HTTPServer* SERVER_PTR;

void sigintHandler(int signal) {
    if (SERVER_PTR) {
        SERVER_PTR->requestStop();
    }
}

int main() {
    std::signal(SIGINT, sigintHandler);

    myhttp::ConfigReader config_reader{};
    myhttp::Config config;
    try {
        config = config_reader.readConfig("./config.toml");
    } catch (std::runtime_error const& err) {
        std::cerr << std::format("Failed to parse config file: {}", err.what());
        exit(1);
    }

    std::unordered_map<std::string, std::vector<myhttp::Mount>> host_to_mounts;
    host_to_mounts.reserve(config.hosts.size());

    for (auto const& [host, host_conf] : config.hosts) {
        host_to_mounts.emplace(host, host_conf.mounts);
    }

    myhttp::Router router(host_to_mounts);

    try {
        router.validateMounts();
    } catch (std::runtime_error const& err) {
        std::cerr << std::format("Router validation failed: {}", err.what());
        exit(1);
    }

    myhttp::HTTPServer server(
        {.authenticator = std::move(config), .router = std::move(router)});

    SERVER_PTR = &server;

    try {
        server.listenAndServe("127.0.0.1", "8000");
    } catch (std::runtime_error const& e) {
        std::cerr << std::format("Server failed to start: {}", e.what());
        exit(1);
    }
    return 0;
}