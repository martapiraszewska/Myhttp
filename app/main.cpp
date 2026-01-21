#include <iostream>
#include <stdexcept>

#include "myhttp/HTTPServer.hpp"

// This doesn't look great but I don't know how to handle sigint better
myhttp::HTTPServer* SERVER_PTR;

void sigintHandler(int signal) {
    if (SERVER_PTR) {
        SERVER_PTR->requestStop();
    }
}

int main() {
    myhttp::HTTPServer server{};

    SERVER_PTR = &server;

    std::signal(SIGINT, sigintHandler);

    try {
        server.listenAndServe("127.0.0.1", "8000");
    } catch (std::runtime_error const& e) {
        std::cerr << std::format("Server failed to start: {}", e.what());
        exit(1);
    }
    return 0;
}