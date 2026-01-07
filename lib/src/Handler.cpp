#include "myhttp/Handler.h"
#include <iostream>

namespace myhttp {

const std::unordered_map<std::string, std::string> MIME_TYPES = {
    {".html", "text/html"},
    {".css", "text/css"},
    {".js", "application/javascript"},
    {".png", "image/png"},
    {".jpg", "image/jpeg"},
    {".jpeg", "image/jpeg"},
    {".json", "application/json"},
    {".txt", "text/plain"}
};

Response Handler::handle(const Request& request)
{
    Response response;
    switch(request.method)
    {
        case HttpMethod::GET:
            response = handleGet(request);
            break;
        // case HttpMethod::POST:
        //     response = handlePost(request);
        //     break;
        case HttpMethod::DELETE:
            response = handleDelete(request);
            break;
        default:
            response = handleError(HttpStatusCode::METHOD_NOT_ALLOWED, std::unordered_map<std::string, std::string>{{"Allow", "HEAD, GET, POST, DELETE"}});
    }
    return response;
}

Response Handler::handleGet(const Request& request) {
    const fs::path path("." + request.path);

    // ignoring symlinks for now
    if (fs::is_directory(path)) {
        return handleGetDirectory(request);
    }
    if (fs::is_regular_file(path)) {
        return handleGetFile(request);
    }
    Response response = handleError(HttpStatusCode::NOT_FOUND);
    return response;
}

Response Handler::handleGetDirectory(const Request& request) {
    Response response;
    // won't work without ".", will be changed later with a router, for now it's sufficient
    const fs::path path("." + request.path);


    if (fs::exists(path / fs::path("index.html"))) {
        response.body = getFileContent(path / "index.html");
    }
    else {
        response.body = generateIndexHtml(path);
    }

    const std::string extension = ".html";
    const std::string mime_type = getMimeType(extension);

    long size = response.body.size();

    response.headers.insert({"Content-Type", mime_type});
    response.headers.insert({"Content-Length", std::to_string(size)});

    response.status = HttpStatusCode::OK;

    return response;

}

std::string Handler::generateIndexHtml(const fs::path& path) {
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
    for (const auto& file : directory_content)
    {
        // na razie ścieżka = nazwa pliku
        // nie będzie działać rekursywnie
        index << "  <li><a href=\""
             << file << "\">"
             << file << "</a></li>\n";
    }

    index << "</ul>\n";
    index << "</body>";
    index << "</html>";

    return index.str();
}

std::vector<std::string> Handler::getDirectoryContent(const fs::path& path) {
    std::vector<std::string> directory_content;

    for (const auto & entry : fs::directory_iterator(path)) {
        directory_content.push_back(entry.path().filename().string());
    }

    return directory_content;
}

Response Handler::handleGetFile(const Request& request) {
    Response response;

    const fs::path path("." + request.path);

    const std::string extension = path.extension();
    const std::string mime_type = getMimeType(extension);

    response.body = getFileContent(path);
    const auto size = response.body.size();

    response.headers.insert({"Content-Type", mime_type});
    response.headers.insert({"Content-Length", std::to_string(size)});

    response.status = HttpStatusCode::OK;
    return response;
}

std::string Handler::getMimeType(const std::string& extension) {
    if (MIME_TYPES.find(extension) == MIME_TYPES.end()) {
        return "application/octet-stream";
    }
    return MIME_TYPES.at(extension);
}

std::string Handler::getFileContent(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);

    if (!file.is_open()) {
        // change to NOT_FOUND response
        throw std::runtime_error("cannot open file");
    }

    std::string content(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    return content;
}

Response Handler::handleError(const HttpStatusCode code, const std::optional<std::unordered_map<std::string, std::string>>& headers) {
    Response response;
    response.status = code;
    response.headers.insert({"Content-Length", "0"});

    if (headers) {
        for (auto& [key, value]: *headers) {
            response.headers.insert({key, value});
        }
    }

    return response;
}

// Response Handler::handlePost(const Request& request);

Response Handler::handleDelete(const Request& request) {
    const fs::path path("." + request.path);

    // ignoring symlinks for now
    if (fs::is_directory(path)) {
        return handleDeleteDirectory(request);
    }
    if (fs::is_regular_file(path)) {
        return handleDeleteFile(request);
    }
    Response response = handleError(HttpStatusCode::NOT_FOUND);
    return response;
}

Response Handler::handleDeleteDirectory(const Request& request) {
    Response response;
    const fs::path path("." + request.path);

    try {
        if (fs::remove_all(path)) {
            std::cout << "directory " << path << "deleted.\n";
            response.status = HttpStatusCode::NO_CONTENT;
        }
        else {
            std::cout << "directory " << path << " not found.\n";
            response = handleError(HttpStatusCode::NOT_FOUND);
        }
    }
        catch(const std::filesystem::filesystem_error& err) {
        std::cout << "filesystem error: " << err.what() << '\n';
    }

    return response;
}

Response Handler::handleDeleteFile(const Request& request) {
    Response response;
    const fs::path path("." + request.path);

    try {
        if (fs::remove(path)) {
            std::cout << "file " << path << " deleted.\n";
            response.status = HttpStatusCode::NO_CONTENT;
        }
        else {
            std::cout << "file " << path << " not found.\n";
            response = handleError(HttpStatusCode::NOT_FOUND);
        }
    }
        catch(const std::filesystem::filesystem_error& err) {
        std::cout << "filesystem error: " << err.what() << '\n';
    }

    return response;
}


}  // namespace myhttp

// TODO
// path traversal
// POST DELETE
// routing
// symlinks
// logs