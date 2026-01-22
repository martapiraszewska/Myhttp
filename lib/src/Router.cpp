#include "myhttp/Router.h"

#include <sys/types.h>

#include <algorithm>
#include <expected>
#include <filesystem>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "myhttp/Config.h"
#include "myhttp/Response.h"

namespace myhttp {

namespace fs = std::filesystem;

Router::Router(std::unordered_map<std::string, std::vector<Mount>> const&
                   host_to_mounts) noexcept
    : host_to_mounts_(host_to_mounts) {
    sortMounts();
};

std::expected<RouteResult, RouteError> Router::route(
    RouteKey route_key) const noexcept {
    route_key.host = normalizeHost(route_key.host);
    auto const found = host_to_mounts_.find(std::string(route_key.host));
    if (found == host_to_mounts_.cend()) {
        return std::unexpected(RouteError{
            .status = HttpStatusCode::NOT_FOUND,
            .message = std::format("Host {} not found", route_key.host)});
    }
    auto const& mounts = found->second;

    auto const iter = std::ranges::find_if(
        mounts, [path = route_key.request_path](Mount const& mount) {
            return path.starts_with(mount.location);
        });

    if (iter == mounts.cend()) {
        return std::unexpected(
            RouteError{.status = HttpStatusCode::NOT_FOUND,
                       .message = std::format("No route matches for {}",
                                              route_key.request_path)});
    }
    Mount const& mount = *iter;

    std::vector<std::string> children_mounts =
        findChildrenMounts(mount.location, mounts);

    return RouteResult{
        .root = mount.root,
        .resourcePath =
            std::string(route_key.request_path.substr(mount.location.size())),
        .childrenMounts = children_mounts};
}

void Router::sortMounts() noexcept {
    auto constexpr sort_predicate = [](Mount const& a, Mount const& b) {
        return a.location.size() > b.location.size();
    };

    for (auto& pair : host_to_mounts_) {
        auto& mounts = pair.second;
        std::ranges::sort(mounts, sort_predicate);
    }
};

void Router::validateMounts(
    std::unordered_map<std::string, std::vector<Mount>> const& host_to_mounts) {
    for (auto const& pair : host_to_mounts) {
        auto const& mounts = pair.second;

        for (auto const& mount : mounts) {
            if (!fs::exists(mount.root)) {
                throw std::runtime_error(
                    std::format("Root: {} doesn't exist", mount.root));
            }

            if (!fs::is_directory(mount.root)) {
                throw std::runtime_error(
                    std::format("Root: {} is not a directory", mount.root));
            }

            if (!fs::path(mount.root).is_absolute()) {
                throw std::runtime_error(
                    std::format("Root: {} is not absolute", mount.root));
            }
        }
    }
}

std::vector<std::string> Router::findChildrenMounts(
    std::string_view parent_location,
    std::vector<Mount> const& mounts) noexcept {
    std::vector<std::string> children;

    for (auto const& mount : mounts) {
        if (!mount.location.starts_with(parent_location)) {
            continue;
        }

        auto rest =
            std::string_view(mount.location).substr(parent_location.size());

        if (rest.empty() || rest.back() != '/') {
            continue;
        }
        rest.remove_suffix(1);
        children.emplace_back(rest);
    }

    return children;
}
std::string_view Router::normalizeHost(std::string_view host) {
    auto const pos = host.find(':');
    if (pos == std::string_view::npos) {
        return host;
    }
    return host.substr(0, pos);
};

}  // namespace myhttp