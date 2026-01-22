#include "myhttp/Handler.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

#include "myhttp/Request.h"
#include "myhttp/Response.h"

namespace myhttp {

std::unordered_map<std::string, std::string> const MIME_TYPES = {
    {".html", "text/html"},
    {".css", "text/css"},
    {".js", "application/javascript"},
    {".png", "image/png"},
    {".jpg", "image/jpeg"},
    {".jpeg", "image/jpeg"},
    {".json", "application/json"},
    {".txt", "text/plain"}};

std::unordered_map<std::string, std::string> const MIME_TO_EXT = {
    {"text/html", ".html"},
    {"text/css", ".css"},
    {"application/javascript", ".js"},
    {"image/png", ".png"},
    {"image/jpeg", ".jpg"},
    {"application/json", ".json"},
    {"text/plain", ".txt"}};

Response Handler::handle(Request const& request, RouteResult const& route_res) {
    Response response;
    switch (request.method) {
        case HttpMethod::GET:
            response = handleGet(request, route_res);
            break;
        case HttpMethod::POST:
            response = handlePost(request, route_res);
            break;
        case HttpMethod::DELETE:
            response = handleDelete(request, route_res);
            break;
        default:
            response = handleError(HttpStatusCode::METHOD_NOT_ALLOWED,
                                   std::unordered_map<std::string, std::string>{
                                       {"Allow", "HEAD, GET, POST, DELETE"}});
    }
    return response;
}

Response Handler::handleGet(Request const& request,
                            RouteResult const& route_res) {
    fs::path const path(route_res.root / route_res.resourcePath);

    std::cout << path;

    // ignoring symlinks for now
    if (fs::is_directory(path)) {
        return handleGetDirectory(request, route_res);
    }
    if (fs::is_regular_file(path)) {
        return handleGetFile(request, route_res);
    }
    Response response = handleError(HttpStatusCode::NOT_FOUND);
    return response;
}

Response Handler::handleGetDirectory(Request const& request,
                                     RouteResult const& route_res) {
    Response response;
    // won't work without ".", will be changed later with a router, for now it's
    // sufficient
    // fs::path const path("." + request.path);
    fs::path const path(route_res.root / route_res.resourcePath);

    if (fs::exists(path / fs::path("index.html"))) {
        response.body = getFileContent(path / "index.html");
    } else {
        // response.body = generateIndexHtml(request.path);
        response.body = generateIndexHtml(route_res);
    }

    std::string const extension = ".html";
    std::string const mime_type = getMimeType(extension);

    auto size = response.body.size();

    response.headers.insert({"Content-Type", mime_type});
    response.headers.insert({"Content-Length", std::to_string(size)});

    response.status = HttpStatusCode::OK;

    return response;
}

// std::string Handler::generateIndexHtml(std::string const& path) {
std::string Handler::generateIndexHtml(RouteResult const& route_res) {
    // fs::path path(route_res.root / route_res.resourcePath);
    // fs::path path("." / path);
    std::string const path(route_res.root / route_res.resourcePath);

    std::vector<std::string> directory_content = getDirectoryContent(path);

    std::ostringstream index;

    index << "<!DOCTYPE HTML>";
    index << "<html lang=\"en\">";
    index << "<head>";
    index << "<meta charset=\"UTF-8\">";
    index << "<title>Przykładowa strona z indeksem</title>";
    index << "</head>";
    index << "<body>";
    index << "<ul>\n";
    for (auto const& file : directory_content) {
        if (fs::is_directory(file)) {
            index << "  <li><a href=\"" << file + "/" << "\">" << file + "/"
                  << "</a></li>\n";
        } else {
            index << "  <li><a href=\"" << file << "\">" << file
                  << "</a></li>\n";
        }
    }
    std::cout << route_res.root;
    std::cout << route_res.resourcePath;
    std::cout << "----------------------\n"
              << route_res.childrenMounts.empty() << "----------------------\n";
    for (auto const& mount_file : route_res.childrenMounts) {
        index << "  <li><a href=\"" << mount_file << "\">" << mount_file
              << "</a></li>\n";
    }

    index << "</ul>\n";
    index << "</body>";
    index << "</html>";

    return index.str();
}

std::vector<std::string> Handler::getDirectoryContent(fs::path const& path) {
    std::vector<std::string> directory_content;

    for (auto const& entry : fs::directory_iterator(path)) {
        directory_content.push_back(entry.path().filename().string());
    }

    return directory_content;
}

Response Handler::handleGetFile(Request const& request,
                                RouteResult const& route_res) {
    Response response;

    // fs::path const path("." + request.path);
    fs::path const path(route_res.root / route_res.resourcePath);

    std::string const extension = path.extension();
    std::string const mime_type = getMimeType(extension);

    response.body = getFileContent(path);
    auto const size = response.body.size();

    response.headers.insert({"Content-Type", mime_type});
    response.headers.insert({"Content-Length", std::to_string(size)});

    response.status = HttpStatusCode::OK;
    return response;
}

std::string Handler::getMimeType(std::string const& extension) {
    if (MIME_TYPES.find(extension) == MIME_TYPES.end()) {
        return "application/octet-stream";
    }
    return MIME_TYPES.at(extension);
}

std::string Handler::getFileContent(fs::path const& path) {
    std::ifstream file(path, std::ios::binary);

    if (!file.is_open()) {
        // change to NOT_FOUND response
        throw std::runtime_error("cannot open file");
    }

    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    return content;
}

Response Handler::handleError(
    HttpStatusCode const code,
    std::optional<std::unordered_map<std::string, std::string>> const&
        headers) {
    Response response;
    response.status = code;
    response.headers.insert({"Content-Length", "0"});

    if (headers) {
        for (auto const& [key, value] : *headers) {
            response.headers.insert({key, value});
        }
    }

    return response;
}

// Response Handler::handlePost(const Request& request);

Response Handler::handleDelete(Request const& request,
                               RouteResult const& route_res) {
    // fs::path const path("." + request.path);
    fs::path const path(route_res.root / route_res.resourcePath);

    // ignoring symlinks for now
    if (fs::is_directory(path)) {
        return handleDeleteDirectory(request, route_res);
    }
    if (fs::is_regular_file(path)) {
        return handleDeleteFile(request, route_res);
    }
    Response response = handleError(HttpStatusCode::NOT_FOUND);
    return response;
}

Response Handler::handleDeleteDirectory(Request const& request,
                                        RouteResult const& route_res) {
    Response response;
    // fs::path const path("." + request.path);
    fs::path const path(route_res.root / route_res.resourcePath);

    try {
        if (fs::remove_all(path) != 0U) {
            std::cout << "directory " << path << "deleted.\n";
            response.status = HttpStatusCode::NO_CONTENT;
        } else {
            std::cout << "directory " << path << " not found.\n";
            response = handleError(HttpStatusCode::NOT_FOUND);
        }
    } catch (std::filesystem::filesystem_error const& err) {
        std::cout << "filesystem error: " << err.what() << '\n';
    }

    return response;
}

Response Handler::handleDeleteFile(Request const& request,
                                   RouteResult const& route_res) {
    Response response;
    // fs::path const path("." + request.path);
    fs::path const path(route_res.root / route_res.resourcePath);

    try {
        if (fs::remove(path)) {
            std::cout << "file " << path << " deleted.\n";
            response.status = HttpStatusCode::NO_CONTENT;
        } else {
            std::cout << "file " << path << " not found.\n";
            response = handleError(HttpStatusCode::NOT_FOUND);
        }
    } catch (std::filesystem::filesystem_error const& err) {
        std::cout << "filesystem error: " << err.what() << '\n';
    }

    return response;
}

Response Handler::handlePost(Request const& request,
                             RouteResult const& route_res) {
    // check if path is correct, for now return bad_request
    fs::path const path("." + request.path);
    // fs::path const path(route_res.root / route_res.resourcePath);

    if (path.has_extension()) {
        return handlePostFile(request, path);
    }

    if (!request.headers.contains("Content-Type")) {
        return handleError(HttpStatusCode::UNSUPORTED_MEDIA_TYPE);
    }

    // handle multipart
    std::string const& content_type = request.headers.at("Content-Type");
    if (content_type.find("multipart/form-data") != std::string::npos) {
        // TO JEST MULTIPART
        return handlePostMultipart(request, route_res);
    }

    auto extension =
        getExtensionFromMimeType(request.headers.at("Content-Type"));

    if (extension) {
        fs::path const new_path = path / fs::path(*extension);
        return handlePostFile(request, new_path);
    }

    return handleError(HttpStatusCode::UNSUPORTED_MEDIA_TYPE);
}

std::optional<std::string> Handler::getExtensionFromMimeType(
    std::string const& mime_type) {
    auto it = MIME_TO_EXT.find(mime_type);
    if (it == MIME_TO_EXT.end()) {
        return std::nullopt;
    }
    return it->second;
}

Response Handler::handlePostFile(Request const& request, fs::path const& path) {
    Response response;
    std::ofstream file(path, std::ios::binary);

    if (!file.is_open()) {
        return handleError(HttpStatusCode::BAD_REQUEST);
    }

    file.write(reinterpret_cast<char const*>(request.body.data()),
               request.body.size());

    file.close();

    response.status = HttpStatusCode::CREATED;
    response.headers.insert({"Content-Length", "0"});

    return response;
}

std::optional<std::string> Handler::getBoundary(
    std::string const& content_type) {
    auto pos = content_type.find("boundary=");
    if (pos == std::string::npos) {
        return std::nullopt;
    }
    return "--" + content_type.substr(pos + 9);
}

Response Handler::handlePostMultipart(Request const& request,
                                      RouteResult const& route_res) {
    Response response;
    std::string const& content_type = request.headers.at("Content-Type");

    auto boundary = getBoundary(content_type);

    if (!boundary.has_value()) {
        return handleError(HttpStatusCode::BAD_REQUEST);
    }

    static constexpr std::string_view separator = "\r\n\r\n";
    size_t pos = 0;

    while (true) {
        size_t start_pos = request.body.find(*boundary, pos);
        if (start_pos == std::string::npos) {
            break;
        }

        // check if end
        start_pos += boundary->size();
        if (request.body.compare(start_pos, 2, "--") == 0) {
            break;
        }

        if (request.body.compare(start_pos, 2, "\r\n") == 0) {
            start_pos += 2;
        }

        size_t header_end = request.body.find(separator, start_pos);
        if (header_end == std::string::npos) {
            break;
        }

        std::string headers_text =
            request.body.substr(start_pos, header_end - start_pos);

        auto headers = parseHeaders(headers_text);

        size_t data_start = header_end + separator.size();
        size_t data_end = request.body.find("\r\n" + *boundary, data_start);

        if (data_end == std::string::npos) {
            break;
        }

        std::string body =
            request.body.substr(data_start, data_end - data_start);

        // obsłużyć exception!!!!!!
        auto content_disposition = headers.at("Content-Disposition");

        auto elements = separateLines(content_disposition, "; ");

        std::string file_name;

        for (auto const& element : elements) {
            if (element.contains("filename=")) {
                auto start = element.find_first_of('"');
                auto end = element.find_last_of('"');
                if (start == std::string::npos) {
                    break;
                }

                file_name = element.substr(start + 1, end - start - 1);
            }
        }
        std::cout << "\nThis is file name: " << file_name << "\n";

        fs::path const path = file_name;
        std::ofstream file(path, std::ios::binary);

        if (!file.is_open()) {
            return handleError(HttpStatusCode::BAD_REQUEST);
        }

        file << std::string_view(reinterpret_cast<char const*>(body.data()),
                                 body.size());

        file.close();

        pos = data_end;
    }

    // std::cout << "\n";
    // std::cout << request.body << "\n";
    // test print
    // std::cout << *boundary << "\n";

    response.status = HttpStatusCode::CREATED;
    response.headers.insert({"Content-Length", "0"});
    return response;
}

std::unordered_map<std::string, std::string> Handler::parseHeaders(
    std::string const& headers_text) {
    std::unordered_map<std::string, std::string> headers;

    auto lines = separateLines(std::string_view(headers_text));

    for (auto l : lines) {
        std::cout << "Here it comes\n" << l << "\n";
    }

    if (lines.empty()) {
        return headers;
    }

    for (auto const& line : lines) {
        auto const pos = line.find(':');
        if (pos == std::string::npos) {
            continue;
        }

        std::string const header_name = line.substr(0, pos);
        std::string header_value = line.substr(pos + 1);

        if (!header_value.empty() && header_value[0] == ' ') {
            header_value.erase(0, 1);
        }

        headers.insert({header_name, header_value});
    }

    return headers;
}

std::vector<std::string> Handler::separateLines(
    std::string_view text, std::string const& separator) noexcept {
    std::vector<std::string> lines;
    std::size_t start = 0;

    while (true) {
        std::size_t const pos = text.find(separator, start);

        if (pos == std::string::npos) {
            lines.emplace_back(text.substr(start));
            break;
        }

        lines.emplace_back(text.substr(start, pos - start));
        start = pos + 2;
    }

    return lines;
}

}  // namespace myhttp
