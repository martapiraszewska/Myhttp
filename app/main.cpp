#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "myhttp/HTTPServer.hpp"

int main() {
    HTTPServer server{};
    try {
        server.listenAndServe("127.0.0.1", "8000");
    } catch (const std::runtime_error& e) {
        std::cerr << std::format("Server failed to start: {}", e.what());
        exit(1);
    }
    return 0;
}