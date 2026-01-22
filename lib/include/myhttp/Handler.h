#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "Request.h"
#include "Response.h"
#include "myhttp/Router.h"

namespace myhttp {
namespace fs = std::filesystem;

extern std::unordered_map<std::string, std::string> const MIME_TYPES;

class Handler {
public:
    Handler() = default;
    Response handle(Request const& request, RouteResult const& route_res);
    Response handleError(
        HttpStatusCode const,
        std::optional<std::unordered_map<std::string, std::string>> const&
            headers = std::nullopt);

private:
    Response handleGet(Request const& request, RouteResult const& route_res);
    Response handlePost(Request const& request, RouteResult const& route_res);
    Response handleDelete(Request const& request, RouteResult const& route_res);

    Response handleGetDirectory(Request const& request,
                                RouteResult const& route_res);
    Response handleGetFile(Request const& request,
                           RouteResult const& route_res);

    Response handleDeleteFile(Request const& request,
                              RouteResult const& route_res);
    Response handleDeleteDirectory(Request const& request,
                                   RouteResult const& route_res);

    Response handlePostFile(Request const& request, fs::path const& path);
    Response handlePostMultipart(Request const& request,
                                 RouteResult const& route_res);

    std::string getMimeType(std::string const& extension);
    std::optional<std::string> getExtensionFromMimeType(
        std::string const& mime_type);

    std::string getFileContent(fs::path const& path);

    std::string generateIndexHtml(fs::path const& path);
    std::string generateIndexHtml(RouteResult const& route_res);
    std::string generateIndexHtml(std::string const& path);
    std::vector<std::string> getDirectoryContent(fs::path const& path);

    std::optional<std::string> getBoundary(std::string const& content_type);
    std::unordered_map<std::string, std::string> parseHeaders(
        std::string const& headers_text);

    std::vector<std::string> separateLines(
        std::string_view text, std::string const& separator = "\r\n") noexcept;
};

}  // namespace myhttp
