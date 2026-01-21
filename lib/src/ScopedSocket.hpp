#pragma once

#include <unistd.h>

namespace myhttp {

struct ScopedSocket {
    int sock;

    explicit ScopedSocket(int socket) : sock(socket) {}
    ~ScopedSocket() {
        if (sock != -1) {
            close(sock);
        }
    }

    ScopedSocket(ScopedSocket const&) = delete;
    ScopedSocket& operator=(ScopedSocket const&) = delete;

    ScopedSocket(ScopedSocket&& other) noexcept : sock(other.sock) {
        other.sock = -1;
    }

    ScopedSocket& operator=(ScopedSocket&& other) noexcept {
        if (this != &other) {
            if (sock != -1) {
                close(sock);
            }
            sock = other.sock;
            other.sock = -1;
        }
        return *this;
    }
};
}  // namespace myhttp
