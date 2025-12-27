#include <catch2/catch_test_macros.hpp>

#include "../lib/include/myhttp/ConfigReader.h"
#include "../lib/include/myhttp/RequestReader.h"
#include "../lib/include/myhttp/ResponseWriter.h"

using namespace std::string_view_literals;

TEST_CASE("parse toml file", "[ConfigReader]") {
    static constexpr auto source = R"(
        [server]
        port = 8000
        [http]
        max_request_size = 100000
        max_header_size = 1000
        [clients]
        john = { directory = "/server/john", auth = "Basic", password = "passwordJohn" }
        kate   = { directory = "/server/kate", auth = "Bearer", token = "xyz456token" }
        [hosts]
        "example" = "/server/example"
        "test"  = "/server/test"
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    myhttp::Config config = config_reader.readConfigFromTable(tbl);
    REQUIRE(config.port == 8000);
    REQUIRE(config.max_request_size == 100000);
    REQUIRE(config.max_header_size == 1000);
    REQUIRE(config.hosts["example"] == "/server/example");
    REQUIRE(config.hosts["test"] == "/server/test");
    REQUIRE(config.clients["john"].directory == "/server/john");
    REQUIRE(config.clients["john"].auth == "Basic");
    REQUIRE(config.clients["john"].password == "passwordJohn");
    REQUIRE(config.clients["john"].token.empty());
    REQUIRE(config.clients["kate"].directory == "/server/kate");
    REQUIRE(config.clients["kate"].auth == "Bearer");
    REQUIRE(config.clients["kate"].password.empty());
    REQUIRE(config.clients["kate"].token == "xyz456token");
}

TEST_CASE("parse toml file no clients", "[ConfigReader]") {
    static constexpr auto source = R"(
        [server]
        port = 8000
        [hosts]
        "example" = "/server/example"
        "test"  = "/server/test"
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    myhttp::Config config = config_reader.readConfigFromTable(tbl);
    REQUIRE(config.clients.empty());
}

TEST_CASE("ConfigReader", "[parse toml file no hosts]") {
    static constexpr auto source = R"(
        [server]
        port = 8000
        [clients]
        john = { directory = "/server/john", auth = "Basic", password = "passwordJohn" }
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    myhttp::Config config = config_reader.readConfigFromTable(tbl);
    REQUIRE(config.hosts.empty());
}

TEST_CASE("parse toml file no portConfigReader", "[ConfigReader]") {
    static constexpr auto source = R"(
        [server]
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    REQUIRE_THROWS_AS(config_reader.readConfigFromTable(tbl),
                      std::runtime_error);
}

TEST_CASE("ConfigReader", "[parse toml file incorrect port type]") {
    static constexpr auto source = R"(
        [server]
        port = "8000"
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    REQUIRE_THROWS_AS(config_reader.readConfigFromTable(tbl),
                      std::runtime_error);
}

TEST_CASE("parse toml file default max request size", "[ConfigReader]") {
    static constexpr auto source = R"(
        [server]
        port = 8000
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    myhttp::Config config = config_reader.readConfigFromTable(tbl);
    REQUIRE(config.max_request_size == 1024 * 1024);
}

TEST_CASE("parse toml file default max header size", "[ConfigReader]") {
    static constexpr auto source = R"(
        [server]
        port = 8000
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    myhttp::Config config = config_reader.readConfigFromTable(tbl);
    REQUIRE(config.max_header_size == 8 * 1024);
}

TEST_CASE("read get request", "[RequestReader]") {
    std::string request_text =
        "GET /secret.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "Authorization: Basic am9objpwYXNzd29yZEpvaG4=\r\n"
        "User-Agent: curl/7.81.0\r\n"
        "Accept: */*\r\n"
        "\r\n";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};
    RequestReader request_reader = RequestReader();
    myhttp::Request request;
    std::optional<myhttp::Request> optRequest =
        request_reader.read(raw_request);

    REQUIRE(optRequest);
    if (optRequest) {
        request = *optRequest;
    }

    REQUIRE(request.method == myhttp::HttpMethod::GET);
    REQUIRE(request.path == "/secret.txt");
    REQUIRE(request.httpVersion == "HTTP/1.1");
    REQUIRE(request.host == "localhost:8080");
    REQUIRE(request.authType == myhttp::AuthType::BASIC);
    REQUIRE(request.authData == "am9objpwYXNzd29yZEpvaG4=");
}

TEST_CASE("read post request", "[RequestReader]") {
    std::string request_text =
        "POST /test1.txt HTTP/1.1\r\n"
        "Host: 127.0.0.1:8080\r\n"
        "User-Agent: curl/7.81.0\r\n"
        "Accept: */*\r\n"
        "Content-Length: 191\r\n"
        "Content-Type: multipart/form-data; "
        "boundary=------------------------983c17be7252655a\r\n"
        "\r\n"
        "--------------------------983c17be7252655a\r\n"
        "Content-Disposition: form-data; name=\"file\"; "
        "filename=\"test1.txt\"\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "test\r\n"
        "--------------------------983c17be7252655a--\r\n";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};
    RequestReader request_reader = RequestReader();
    myhttp::Request request;
    std::optional<myhttp::Request> optRequest =
        request_reader.read(raw_request);

    REQUIRE(optRequest);
    if (optRequest) {
        request = *optRequest;
    }

    REQUIRE(request.method == myhttp::HttpMethod::POST);
    REQUIRE(request.path == "/test1.txt");
    REQUIRE(request.httpVersion == "HTTP/1.1");
    REQUIRE(request.host == "127.0.0.1:8080");
    REQUIRE(request.authType == myhttp::AuthType::NONE);
    REQUIRE(request.authData.empty());
    REQUIRE(request.contentLength == 191);
    REQUIRE(request.contentType ==
            "multipart/form-data; "
            "boundary=------------------------983c17be7252655a");
}

TEST_CASE("read delete request", "[RequestReader]") {
    std::string request_text =
        "DELETE /test1.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "User-Agent: curl/7.81.0\r\n"
        "Accept: */*\r\n"
        "\r\n";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};
    RequestReader request_reader = RequestReader();
    myhttp::Request request;
    std::optional<myhttp::Request> optRequest =
        request_reader.read(raw_request);

    REQUIRE(optRequest);
    if (optRequest) {
        request = *optRequest;
    }
    REQUIRE(request.method == myhttp::HttpMethod::DELETE);
    REQUIRE(request.path == "/test1.txt");
    REQUIRE(request.httpVersion == "HTTP/1.1");
    REQUIRE(request.host == "localhost:8080");
}

TEST_CASE("request is missing header separator", "[RequestReader]") {
    std::string request_text =
        "GET /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};

    RequestReader request_reader;
    auto request = request_reader.read(raw_request);

    REQUIRE_FALSE(request.has_value());
}

TEST_CASE("request has invalid start line", "[RequestReader]") {
    std::string request_text =
        "GET /test.txt\r\n"
        "Host: localhost:8080\r\n"
        "\r\n";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};
    RequestReader request_reader = RequestReader();
    std::optional<myhttp::Request> optRequest =
        request_reader.read(raw_request);

    REQUIRE_FALSE(optRequest);
}

TEST_CASE("request has unknown HTTP method", "[RequestReader]") {
    std::string request_text =
        "PUT /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "\r\n";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};
    RequestReader request_reader = RequestReader();
    myhttp::Request request;
    std::optional<myhttp::Request> optRequest =
        request_reader.read(raw_request);

    REQUIRE(optRequest);
    if (optRequest) {
        request = *optRequest;
    }
    REQUIRE(request.method == myhttp::HttpMethod::UNKNOWN);
}

TEST_CASE("POST request without Content-Length", "[RequestReader]") {
    std::string request_text =
        "POST /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "\r\n"
        "data";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};
    RequestReader request_reader = RequestReader();
    myhttp::Request request;
    std::optional<myhttp::Request> optRequest =
        request_reader.read(raw_request);

    REQUIRE(optRequest);
    if (optRequest) {
        request = *optRequest;
    }

    REQUIRE_FALSE(request_reader.valid(request));
}

TEST_CASE("Request with athorization without data", "[RequestReader]") {
    std::string request_text =
        "GET /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "Authorization: Basic \r\n"
        "\r\n";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};
    RequestReader request_reader = RequestReader();
    myhttp::Request request;
    std::optional<myhttp::Request> optRequest =
        request_reader.read(raw_request);

    REQUIRE(optRequest);
    if (optRequest) {
        request = *optRequest;
    }
    REQUIRE(request.authType == myhttp::AuthType::BASIC);

    REQUIRE_FALSE(request_reader.valid(request));
}

TEST_CASE("Request with invalid Content-Length", "[RequestReader]") {
    std::string request_text =
        "POST /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "Content-Length: abc\r\n"
        "\r\n"
        "data";

    std::span<const std::byte> raw_request{
        reinterpret_cast<const std::byte*>(request_text.data()),
        request_text.size()};
    RequestReader request_reader = RequestReader();
    myhttp::Request request;
    std::optional<myhttp::Request> optRequest =
        request_reader.read(raw_request);

    REQUIRE_FALSE(optRequest);
}

static std::string bytesToString(const std::vector<std::byte>& bytes) {
    return std::string(reinterpret_cast<const char*>(bytes.data()),
                       bytes.size());
}

TEST_CASE("Write simple 200 OK", "[ResponseWriter]") {
    myhttp::Response response;
    response.status = myhttp::HttpStatusCode::OK;
    response.body = "Hello";

    ResponseWriter writer;
    auto raw = writer.write(response);
    auto text = bytesToString(raw);

    REQUIRE(text ==
            "HTTP/1.1 200 OK\r\n"
            "\r\n"
            "Hello");
}

TEST_CASE("Write response with headers", "[ResponseWriter]") {
    myhttp::Response response;
    response.status = myhttp::HttpStatusCode::NOT_FOUND;
    response.body = "Not found";
    response.headers["Content-Type"] = "text/plain";
    response.headers["Content-Length"] = "9";

    ResponseWriter writer;
    auto raw = writer.write(response);
    auto text = bytesToString(raw);

    REQUIRE(text.find("HTTP/1.1 404 Not Found\r\n") != std::string::npos);
    REQUIRE(text.find("Content-Type: text/plain\r\n") != std::string::npos);
    REQUIRE(text.find("Content-Length: 9\r\n") != std::string::npos);
    REQUIRE(text.find("\r\n\r\nNot found") != std::string::npos);
}

TEST_CASE("Write response without body", "[ResponseWriter]") {
    myhttp::Response response;
    response.status = myhttp::HttpStatusCode::OK;
    response.body = "";

    ResponseWriter writer;
    auto raw = writer.write(response);
    auto text = bytesToString(raw);

    REQUIRE(text ==
            "HTTP/1.1 200 OK\r\n"
            "\r\n");
}

TEST_CASE("Write 401 Unauthorized", "[ResponseWriter]") {
    myhttp::Response response;
    response.status = myhttp::HttpStatusCode::UNAUTHORIZED;
    response.body = "Unauthorized";

    ResponseWriter writer;
    auto raw = writer.write(response);
    auto text = bytesToString(raw);

    REQUIRE(text.find("HTTP/1.1 401 Unauthorized\r\n") != std::string::npos);
    REQUIRE(text.find("\r\n\r\nUnauthorized") != std::string::npos);
}

TEST_CASE("correct CRLF separation", "[ResponseWriter]") {
    myhttp::Response response;
    response.status = myhttp::HttpStatusCode::OK;
    response.body = "data";

    ResponseWriter writer;
    auto raw = writer.write(response);
    auto text = bytesToString(raw);

    REQUIRE(text.find("\r\n\r\n") != std::string::npos);
}
