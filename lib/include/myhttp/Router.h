#pragma once

#include <expected>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "Config.h"
#include "myhttp/Response.h"

namespace myhttp {
struct RouteResult {
    std::filesystem::path root;
    std::string resourcePath;
    std::vector<std::string> childrenMounts;
};

struct RouteKey {
    std::string_view host;
    std::string_view request_path;
};

class Router {
public:
    Router(std::unordered_map<std::string, std::vector<Mount>> const&
               host_to_mounts) noexcept;

    std::expected<RouteResult, HttpStatusCode> route(
        RouteKey route_key) const noexcept;

    static void validateMounts(
        std::unordered_map<std::string, std::vector<Mount>> const&);

private:
    std::unordered_map<std::string, std::vector<Mount>> host_to_mounts_;

    void sortMounts() noexcept;

    static std::vector<std::string> findChildrenMounts(
        std::string_view parent_location,
        std::vector<Mount> const& mounts) noexcept;
};

}  // namespace myhttp