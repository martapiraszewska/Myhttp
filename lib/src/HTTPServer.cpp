#include "myhttp/HTTPServer.hpp"

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>

#include <stdexcept>

#include "spdlog/spdlog.h"

HTTPServer::HTTPServer() noexcept : sockfd_(-1) {};

void HTTPServer::listenAndServe(const std::string& host,
                                const std::string& port) {
    try {
        initializeSocket(host, port);
    } catch (const std::runtime_error& e) {
        spdlog::critical(e.what());
        throw e;
    }
    run();
};

void HTTPServer::initializeSocket(const std::string& host,
                                  const std::string& port) {
    addrinfo* bindto_address{};
    addrinfo const hints{.ai_flags = AI_PASSIVE,
                         .ai_family = AF_INET,
                         .ai_socktype = SOCK_STREAM};

    if (getaddrinfo(host.c_str(), port.c_str(), &hints, &bindto_address) != 0) {
        throw std::runtime_error("Failed getaddrinfo");
    }

    sockfd_ = socket(bindto_address->ai_family, bindto_address->ai_socktype,
                     bindto_address->ai_protocol);
    if (sockfd_ == -1) {
        throw std::runtime_error("Failed to create socket");
    }

    if (bind(sockfd_, bindto_address->ai_addr, bindto_address->ai_addrlen) ==
        -1) {
        if (errno == EADDRINUSE) {
            throw std::runtime_error(
                std::format("Port {} is already in use", port));
        }
        throw std::runtime_error(
            std::format("Failed to bind socket: {}", strerror(errno)));
    }
    freeaddrinfo(bindto_address);
    listen(sockfd_, LISTEN_QUEUE_SIZE);
    spdlog::info("Listening on " + host + ":" + port);
}

void HTTPServer::run() {
    while (true) {
        sockaddr_in const client_addr{};
        socklen_t client_len = sizeof(client_addr);

        int const client_socket =
            accept(sockfd_, (sockaddr*)&client_addr, &client_len);

        if (client_socket == -1) {
            spdlog::error("Accept failed: {}", strerror(errno));
            continue;
        }

        handleClient(client_socket, client_addr, client_len);
    }
}

void HTTPServer::handleClient(int client_sock, sockaddr_in client_addr,
                              socklen_t client_len) {
    std::array<char, INET_ADDRSTRLEN> client_ip{};
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip.data(),
              client_ip.size());

    const size_t max_hostname_len = 128;
    std::array<char, max_hostname_len> host{};

    int const result =
        getnameinfo((struct sockaddr*)&client_addr, sizeof(client_addr),
                    host.data(), host.size(), nullptr, 0, 0);

    if (result == 0) {
        spdlog::info("Accepted connection from {}", std::string_view(host));
    } else {
        spdlog::info("Accepted connection from {}",
                     std::string_view(client_ip));
    }
};

HTTPServer::~HTTPServer() noexcept { shutdown(); };

void HTTPServer::shutdown() noexcept {
    if (sockfd_ != -1) {
        close(sockfd_);
    }
}