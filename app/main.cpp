#include <asio/execution_context.hpp>
#include <asio/signal_set.hpp>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "myhttp/HTTPServer.hpp"

int main() {
    HTTPServer server{};

    asio::io_context io_context;
    asio::signal_set signals(io_context, SIGINT);
    signals.async_wait(
        [&server](const asio::error_code&, int) { server.requestStop(); });

    try {
        server.listenAndServe("127.0.0.1", "8000");
    } catch (const std::runtime_error& e) {
        std::cerr << std::format("Server failed to start: {}", e.what());
        exit(1);
    }
    return 0;
}