#include "myhttp/HTTPServer.hpp"

#include <arpa/inet.h>
#include <netdb.h>
#include <spdlog/spdlog.h>
#include <sys/socket.h>

#include <asio/post.hpp>
#include <stdexcept>

HTTPServer::HTTPServer() noexcept
    : sockfd_{-1},
      threadPool_{std::thread::hardware_concurrency()},
      stopRequested_{false} {
    spdlog::info("Using {} worker threads",
                 std::thread::hardware_concurrency());
};

void HTTPServer::listenAndServe(std::string const& host,
                                std::string const& port) {
    try {
        initializeSocket(host, port);
    } catch (std::runtime_error const& e) {
        spdlog::critical(e.what());
        throw;
    }
    run();
};

void HTTPServer::initializeSocket(std::string const& host,
                                  std::string const& port) {
    addrinfo* bindto_address{};
    addrinfo const hints{.ai_flags = AI_PASSIVE,
                         .ai_family = AF_INET,
                         .ai_socktype = SOCK_STREAM};

    if (int res =
            getaddrinfo(host.c_str(), port.c_str(), &hints, &bindto_address);
        res != 0) {
        throw std::runtime_error(
            std::format("Failed getaddrinfo: {}", gai_strerror(res)));
    }

    // This just calls freeaddrinfo when the functions exits from any point.
    std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> addr_ptr(bindto_address,
                                                                freeaddrinfo);

    sockfd_ = socket(bindto_address->ai_family, bindto_address->ai_socktype,
                     bindto_address->ai_protocol);
    if (sockfd_ == -1) {
        throw std::system_error(errno, std::system_category(),
                                "Socket creation failed");
    }

    if (bind(sockfd_, bindto_address->ai_addr, bindto_address->ai_addrlen) ==
        -1) {
        if (errno == EADDRINUSE) {
            throw std::runtime_error(
                std::format("Cannot bind to {} (adress already in use)", port));
        }
        throw std::system_error(errno, std::system_category(),
                                "Socket bind failed");
    }
    listen(sockfd_, LISTEN_QUEUE_SIZE);
    spdlog::info("Listening on " + host + ":" + port);
}

void HTTPServer::closeSocket() noexcept {
    if (sockfd_ != -1) {
        close(sockfd_);
        sockfd_ = -1;
        spdlog::info("Main socket closed");
    };
};

void HTTPServer::run() noexcept {
    while (!stopRequested_.load()) {
        sockaddr_in const client_addr{};
        socklen_t client_len = sizeof(client_addr);

        int const client_socket =
            accept(sockfd_, (sockaddr*)&client_addr, &client_len);

        if (client_socket == -1) {
            if (stopRequested_.load()) {
                break;
            }

            switch (errno) {
                // TODO! Handle more errors here
                default:
                    spdlog::error("Accept failed: {}",
                                  std::error_code(errno, std::system_category())
                                      .message());
                    continue;
            }
        }
        asio::post(threadPool_, [client_socket, client_addr] {
            handleClient(client_socket, client_addr);
        });
    }
    spdlog::info("Stopped accepting new connections");
}

std::string HTTPServer::resolveClient(sockaddr_in const& client_addr) noexcept {
    std::array<char, INET_ADDRSTRLEN> client_ip{};
    if (inet_ntop(AF_INET, &client_addr.sin_addr, client_ip.data(),
                  client_ip.size()) == nullptr) {
        spdlog::warn("Failed to convert client IP");
    };

    size_t const max_hostname_len = 128;
    std::array<char, max_hostname_len> host{};

    int const result =
        getnameinfo((struct sockaddr*)&client_addr, sizeof(client_addr),
                    host.data(), host.size(), nullptr, 0, 0);

    if (result == 0) {
        spdlog::debug("Resolved address {}", std::string_view(host));
        return host.data();
    }
    spdlog::debug("Failed to resolve {}, error: {}",
                  std::string_view(client_ip), gai_strerror(result));

    return client_ip.data();
}

void HTTPServer::handleClient(int client_sock,
                              sockaddr_in client_addr) noexcept {
    std::string const host = resolveClient(client_addr);

    spdlog::info("Accepted connection from {}", host);

    try {
        std::chrono::seconds(1);
    } catch (std::runtime_error const& e) {
        spdlog::error("Failed to handle request from {}, error: {}", host,
                      e.what());
        return;
    }

    if (client_sock != -1) {
        close(client_sock);
        spdlog::info("Closing {}'s socket", host);
    }
};

void HTTPServer::requestStop() noexcept {
    spdlog::info("Shutdown requested");
    stopRequested_.store(true);
    closeSocket();
}

HTTPServer::~HTTPServer() noexcept { shutdown(); };

void HTTPServer::shutdown() noexcept {
    closeSocket();
    spdlog::info("Waiting for threads to finish");
    threadPool_.join();
    spdlog::info("Shutdown complete");
}