#include "myhttp/HTTPServer.hpp"

#include <arpa/inet.h>
#include <netdb.h>
#include <spdlog/spdlog.h>
#include <sys/poll.h>
#include <sys/socket.h>

#include <array>
#include <asio/post.hpp>
#include <cassert>
#include <cstring>
#include <format>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>

#include "ScopedSocket.hpp"
#include "myhttp/Authenticator.h"
#include "myhttp/Handler.h"
#include "myhttp/Request.h"
#include "myhttp/RequestReader.h"
#include "myhttp/Response.h"
#include "myhttp/ResponseWriter.h"
#include "myhttp/Router.h"

namespace myhttp {

HTTPServer::HTTPServer(Router&& router, Authenticator&& authenticator) noexcept
    : sockfd_{-1},
      threadPool_{std::thread::hardware_concurrency()},
      stopRequested_{false},
      router_{std::move(router)},
      authenticator_(std::move(authenticator)) {
    spdlog::info("Using {} worker threads",
                 std::thread::hardware_concurrency());
};

void HTTPServer::listenAndServe(std::string const& host,
                                std::string const& port) {
    try {
        initializeSocket(host, port);
    } catch (std::system_error const& e) {
        spdlog::critical("System error: {} - errno {}", e.what(),
                         e.code().value());
        throw;
    } catch (std::runtime_error const& e) {
        spdlog::critical("Runtime error: {}", e.what());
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

    // This just calls freeaddrinfo when the function exits from any point.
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
            throw std::runtime_error(std::format(
                "Cannot bind to {}:{} (address already in use)", host, port));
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
        asio::post(threadPool_, [this, client_socket, client_addr] {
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
                              sockaddr_in client_addr) const noexcept {
    std::string const host = resolveClient(client_addr);

    spdlog::info("Accepted connection from {}", host);
    ScopedSocket socket{client_sock};

    Handler handler;
    Request request;
    std::optional<HttpStatusCode> error;
    try {
        request = readRequest(client_sock);
    } catch (HTTPServer::BadRequestError const& e) {
        spdlog::error("Bad request: {}", e.what());
        error = HttpStatusCode::BAD_REQUEST;
    } catch (HTTPServer::FatalIoError const& e) {
        spdlog::error("Fatal read error: {} - errno {}", e.what(),
                      e.code().value());
        error = HttpStatusCode::INTERNAL_SERVER_ERROR;

    } catch (HTTPServer::TimeoutError const& e) {
        spdlog::error(e.what());
        error = HttpStatusCode::REQUEST_TIMEOUT;
    }

    if (error) {
        auto const response = handler.handleError(*error);
        trySendResponse(client_sock, ResponseWriter::write(response));
        return;
    }
    spdlog::debug("Read request successfully");

    auto const request_host = request.headers.find("Host");

    if (request_host == request.headers.cend()) {
        auto const response = handler.handleError(HttpStatusCode::BAD_REQUEST);
        spdlog::error("Host header not present");
        trySendResponse(client_sock, ResponseWriter::write(response));
        return;
    }

    // Authenticate request
    auto const authenticated = authenticator_.authenticate(request);
    if (!authenticated) {
        auto const response = handler.handleError(HttpStatusCode::UNAUTHORIZED);
        spdlog::error("Failed to authenticate");
        trySendResponse(client_sock, ResponseWriter::write(response));
    }

    // Route request
    auto const route_res = router_.route(
        {.host = request_host->second, .request_path = request.path});

    if (!route_res.has_value()) {
        auto const response = handler.handleError(route_res.error().status);
        spdlog::error(route_res.error().message);
        trySendResponse(client_sock, ResponseWriter::write(response));
        return;
    }

    auto const response = handler.handle(request);
    auto const raw_response = ResponseWriter::write(response);

    trySendResponse(client_sock, raw_response);
}

Request HTTPServer::readRequest(int client_sock) {
    constexpr size_t chunk_size = 4096;
    std::array<char, chunk_size> recv_buf{};

    constexpr int timeout_ms = 2000;
    pollfd pfd{.fd = client_sock, .events = POLLIN};

    std::vector<char> buffer;
    RequestReader reader;
    while (true) {
        int const ret = poll(&pfd, 1, timeout_ms);
        if (ret == 0) {
            throw HTTPServer::TimeoutError(
                std::format("Timeout after {}ms", timeout_ms));
        }
        if (ret < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw HTTPServer::FatalIoError(errno, std::system_category(),
                                           "Poll error");
        }

        auto const n_read =
            recv(client_sock, recv_buf.data(), recv_buf.size(), 0);

        std::span<char const> const read_data(recv_buf.data(), n_read);

        if (n_read > 0) {
            buffer.append_range(read_data);
        } else if (n_read == 0) {
            throw HTTPServer::FatalIoError(errno, std::system_category(),
                                           "Connection ended");
        } else {
            if (errno == EINTR) {
                continue;
            }
            throw HTTPServer::FatalIoError(errno, std::system_category(),
                                           "Recv failed");
        }

        auto const read_result = reader.read({buffer.data(), buffer.size()});
        switch (read_result.status) {
            case ReadResultStatus::COMPLETE: {
                return read_result.request.value();
            }
            case ReadResultStatus::KEEP_READING: {
                continue;
            }
            case ReadResultStatus::BAD_REQUEST: {
                throw BadRequestError(read_result.errorMsg);
            }
        }
    }
}

void HTTPServer::sendResponse(int client_sock, std::span<char const> response) {
    size_t total_sent = 0;

    while (total_sent < response.size()) {
        std::span<char const> const to_send = response.subspan(total_sent);

        auto const n_sent =
            send(client_sock, to_send.data(), to_send.size(), MSG_NOSIGNAL);

        if (n_sent > 0) {
            total_sent += n_sent;
        } else if (n_sent == -1 && errno == EINTR) {
            continue;
        } else {
            throw std::system_error(errno, std::system_category());
        }
    }
}

void HTTPServer::trySendResponse(int client_sock,
                                 std::span<char const> response) noexcept {
    try {
        sendResponse(client_sock, response);
    } catch (std::system_error const& e) {
        spdlog::error("Fatal send error: {} - errno {}", e.what(),
                      e.code().value());
        return;
    }
    spdlog::info("Response sent successfully");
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

std::string HTTPServer::generateId(int len) noexcept {
    static constexpr std::string_view chars =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

    static thread_local std::mt19937 gen{std::random_device{}()};
    static thread_local std::uniform_int_distribution<std::size_t> dist(
        0, chars.size() - 1);

    std::string id;
    id.reserve(len);

    for (std::size_t i = 0; i < len; ++i) {
        id.push_back(chars[dist(gen)]);
    }

    return id;
}

}  // namespace myhttp
