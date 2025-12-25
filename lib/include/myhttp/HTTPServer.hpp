#pragma once
#include <netinet/in.h>

#include <asio/thread_pool.hpp>
#include <string>

class HTTPServer {
public:
    HTTPServer() noexcept;
    ~HTTPServer() noexcept;

    HTTPServer(HTTPServer const& server) = delete;
    HTTPServer(HTTPServer&& server) = delete;

    HTTPServer& operator=(HTTPServer const& server) = delete;
    HTTPServer& operator=(HTTPServer&& server) = delete;

    void listenAndServe(std::string const& host, std::string const& port);
    void requestStop() noexcept;

private:
    void initializeSocket(std::string const& host, std::string const& port);
    void closeSocket() noexcept;
    void run() noexcept;
    static void handleClient(int client_sock, sockaddr_in client_addr) noexcept;
    void shutdown() noexcept;

    static std::string resolveClient(sockaddr_in const& client_addr) noexcept;

    int sockfd_;
    asio::thread_pool threadPool_;
    std::atomic<bool> stopRequested_;
    static constexpr int LISTEN_QUEUE_SIZE = 5;
};