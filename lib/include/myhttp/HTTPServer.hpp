#pragma once
#include <netinet/in.h>

#include <string>

class HTTPServer {
public:
    HTTPServer() noexcept;
    ~HTTPServer() noexcept;

    HTTPServer(HTTPServer const& server) = delete;
    HTTPServer(HTTPServer&& server) = delete;

    HTTPServer& operator=(HTTPServer const& server) = delete;
    HTTPServer& operator=(HTTPServer&& server) = delete;

    void listenAndServe(const std::string& host, const std::string& port);

private:
    void initializeSocket(const std::string& host, const std::string& port);
    void run();
    void handleClient(int client_sock, sockaddr_in client_addr,
                      socklen_t client_len);
    void shutdown() noexcept;
    int sockfd_;
    static constexpr int LISTEN_QUEUE_SIZE = 5;
};