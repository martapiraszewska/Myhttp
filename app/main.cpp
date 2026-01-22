#include <iostream>
#include <stdexcept>

#include "myhttp/HTTPServer.hpp"
#include "myhttp/Router.h"
#include "myhttp/ConfigReader.h"

// This doesn't look great but I don't know how to handle sigint better
myhttp::HTTPServer* SERVER_PTR;

void sigintHandler(int signal) {
    if (SERVER_PTR) {
        SERVER_PTR->requestStop();
    }
}

int main() {
    std::signal(SIGINT, sigintHandler);

    // Load this from file later
    std::unordered_map<std::string, std::vector<myhttp::Mount>> const
        host_to_mounts{{"localhost", {{.location = "/", .root = "./"}}}};

    myhttp::Router router(host_to_mounts);

    myhttp::HTTPServer server(std::move(router));

    SERVER_PTR = &server;

    std::signal(SIGINT, sigintHandler);

    myhttp::ConfigReader config_reader{};
    myhttp::Config config = config_reader.readConfig("../config.toml");

    try {
        server.listenAndServe("127.0.0.1", "8000");
    } catch (std::runtime_error const& e) {
        std::cerr << std::format("Server failed to start: {}", e.what());
        exit(1);
    }
    return 0;
}