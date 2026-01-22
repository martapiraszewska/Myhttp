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
    static Response handle(Request const& request, RouteResult const& route_res);
    static Response handleError(
        HttpStatusCode,
        std::optional<std::unordered_map<std::string, std::string>> const&
            headers = std::nullopt);

private:
    static Response handleGet(Request const& request, fs::path const& path);
    static Response handlePost(Request const& request, fs::path const& path);
    static Response handleDelete(Request const& request, fs::path const& path);

    static Response handleGetDirectory(Request const& request,
                                       fs::path const& path);
    static Response handleGetFile(Request const& request, fs::path const& path);

    static Response handleDeleteFile(Request const& request,
                                     fs::path const& path);
    static Response handleDeleteDirectory(Request const& request,
                                          fs::path const& path);

    static Response handlePostFile(Request const& request,
                                   fs::path const& path);
    static Response handlePostMultipart(Request const& request,
                                        fs::path const& path);

    static std::string getMimeType(std::string const& extension);

    static std::optional<std::string> getExtensionFromMimeType(
        std::string const& mime_type);

    static std::string getFileContent(fs::path const& path);

    static std::string generateIndexHtml(fs::path const& path);

    static std::vector<std::string> getDirectoryContent(fs::path const& path);

    static std::optional<std::string> getBoundary(
        std::string const& content_type);

    static std::unordered_map<std::string, std::string> parseHeaders(
        std::string const& headers_text);

    static std::vector<std::string> separateLines(
        std::string_view text, std::string const& separator = "\r\n") noexcept;

    static std::optional<fs::path> makeAbsolute(fs::path const& root,
                                                fs::path const& user_path);
};

}  // namespace myhttp
