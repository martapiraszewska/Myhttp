#pragma once
#include <netinet/in.h>

#include <asio/thread_pool.hpp>
#include <span>
#include <stdexcept>
#include <string>

#include "myhttp/Authenticator.h"
#include "myhttp/Request.h"
#include "myhttp/Router.h"

namespace myhttp {
class HTTPServer {
public:
    HTTPServer(Router&& router, Authenticator&& authenticator) noexcept;
    ~HTTPServer() noexcept;

    HTTPServer(HTTPServer const& server) = delete;
    HTTPServer(HTTPServer&& server) = delete;

    HTTPServer& operator=(HTTPServer const& server) = delete;
    HTTPServer& operator=(HTTPServer&& server) = delete;

    void listenAndServe(std::string const& host, std::string const& port);
    void requestStop() noexcept;

private:
    Router router_;
    Authenticator authenticator_;

    void initializeSocket(std::string const& host, std::string const& port);
    void closeSocket() noexcept;
    void run() noexcept;
    void shutdown() noexcept;
    static std::string generateId(int len) noexcept;

    void handleClient(int client_sock, sockaddr_in client_addr) const noexcept;

    static std::string resolveClient(sockaddr_in const& client_addr) noexcept;

    static Request readRequest(int client_sock);

    static void sendResponse(int client_sock, std::span<char const> response);

    //! Calls sendResponse in a catch block. If error log and return
    static void trySendResponse(int client_sock,
                                std::span<char const> response) noexcept;

    int sockfd_;
    asio::thread_pool threadPool_;
    std::atomic<bool> stopRequested_;
    static constexpr int LISTEN_QUEUE_SIZE = 5;

    struct BadRequestError : std::runtime_error {
        using std::runtime_error::runtime_error;
    };

    struct TimeoutError : std::runtime_error {
        using std::runtime_error::runtime_error;
    };

    struct FatalIoError : std::system_error {
        using std::system_error::system_error;
    };
};
}  // namespace myhttp
