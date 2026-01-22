#pragma once

#include "Response.h"
#include "Request.h"
#include "myhttp/Router.h"
#include <filesystem>
#include <string>
#include <unordered_map>
#include <optional>
#include <vector>

namespace myhttp {
namespace fs = std::filesystem;

extern const std::unordered_map<std::string, std::string> MIME_TYPES;

class Handler {
    public:
        Handler() = default;
        Response handle(const Request& request, RouteResult const& route_res);
        Response handleError(const HttpStatusCode, const std::optional<std::unordered_map<std::string, std::string>>& headers = std::nullopt);

    private:
        Response handleGet(const Request& request);
        Response handlePost(const Request& request);
        Response handleDelete(const Request& request);

        Response handleGetDirectory(const Request& request);
        Response handleGetFile(const Request& request);

        Response handleDeleteFile(const Request& request);
        Response handleDeleteDirectory(const Request& request);

        Response handlePostFile(const Request& request, const fs::path& path);

        std::string getMimeType(const std::string& extension);
        std::optional<std::string> getExtensionFromMimeType(const std::string& mimeType);

        std::string getFileContent(const fs::path& path);

        std::string generateIndexHtml(const fs::path& path);
        std::vector<std::string> getDirectoryContent(const fs::path& path);

};

}  // namespace myhttp
