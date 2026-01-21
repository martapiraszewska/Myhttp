#pragma once
#include <filesystem>
#include <random>
#include <string>
#include <system_error>

class TempDir {
public:
    // Default constructor creates a unique temp directory
    TempDir() {
        std::filesystem::path tmp = std::filesystem::temp_directory_path();
        path_ = tmp / generateRandomName();
        std::filesystem::create_directories(path_);
    }

    // Non-copyable
    TempDir(TempDir const&) = delete;
    TempDir& operator=(TempDir const&) = delete;

    // Movable
    TempDir(TempDir&& other) noexcept : path_(std::move(other.path_)) {
        other.path_.clear();
    }

    TempDir& operator=(TempDir&& other) noexcept {
        if (this != &other) {
            cleanup();
            path_ = std::move(other.path_);
            other.path_.clear();
        }
        return *this;
    }

    ~TempDir() { cleanup(); }

    // Accessor for the path
    std::filesystem::path const& path() const noexcept { return path_; }

private:
    std::filesystem::path path_;

    void cleanup() noexcept {
        if (!path_.empty() && std::filesystem::exists(path_)) {
            std::error_code ec;
            std::filesystem::remove_all(path_, ec);
        }
    }

    static std::string generateRandomName(std::size_t length = 8) {
        char const* const chars = "abcdefghijklmnopqrstuvwxyz0123456789";
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, 35);

        std::string name;
        name.reserve(length);
        for (std::size_t i = 0; i < length; ++i) name += chars[dist(gen)];

        return "tmp_" + name;
    }
};
