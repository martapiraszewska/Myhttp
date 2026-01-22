#include <catch2/catch_test_macros.hpp>

#include "myhttp/ConfigReader.h"
#include "myhttp/RequestReader.h"
#include "myhttp/ResponseWriter.h"
#include "myhttp/Authenticator.h"

namespace myhttp {

TEST_CASE("parse toml file", "[ConfigReader]") {
    static constexpr auto root = std::string_view(R"(
        [server]
        port = 8000

        [http]
        max_request_size = 100000
        max_header_size = 1000

        [auth.jwt]
        jwt_secret = "my-super-secret-key"
        jwt_algorithm = "HS256"
        jwt_verify_exp = true

        [[hosts]]
        host = "example.com"

          [hosts.auth]
          type = "Basic"
          user = "john"
          password = "secret"

          [[hosts.mounts]]
          root = "/data"
          location = "/"

          [[hosts.mounts]]
          root = "/logs"
          location = "/logs"
    )");

    toml::table tbl = toml::parse(root);
    ConfigReader reader;
    Config config = reader.readConfigFromTable(tbl);

    REQUIRE(config.port == 8000);
    REQUIRE(config.max_request_size == 100000);
    REQUIRE(config.max_header_size == 1000);

    REQUIRE(config.jwt_config.secret == "my-super-secret-key");
    REQUIRE(config.jwt_config.algorithm == "HS256");
    REQUIRE(config.jwt_config.verify_exp);

    REQUIRE(config.hosts.size() == 1);
    const auto it = config.hosts.find("example.com");
    REQUIRE(it != config.hosts.end());
    const auto& host = it->second;

    REQUIRE(host.auth.type == "Basic");
    REQUIRE(host.auth.user == "john");
    REQUIRE(host.auth.password == "secret");

    REQUIRE(host.mounts.size() == 2);
    REQUIRE(host.mounts[0].root == "/data");
    REQUIRE(host.mounts[0].location == "/");
    REQUIRE(host.mounts[1].root == "/logs");
    REQUIRE(host.mounts[1].location == "/logs");
}

TEST_CASE("parse toml file with multiple hosts", "[ConfigReader]") {
    static constexpr auto root = std::string_view(R"(
        [server]
        port = 8000

        [auth.jwt]
        jwt_secret = "my-super-secret-key"

        [[hosts]]
        host = "server1.example.com"
        [[hosts.mounts]]
        root = "/var/www"
        location = "/"

        [[hosts]]
        host = "server2.example.com"
        [[hosts.mounts]]
        root = "/data"
        location = "/data"
    )");

    toml::table tbl = toml::parse(root);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    REQUIRE(config.jwt_config.secret == "my-super-secret-key");

    REQUIRE(config.hosts.size() == 2);

    const auto it1 = config.hosts.find("server1.example.com");
    REQUIRE(it1 != config.hosts.end());
    const auto& host1 = it1->second;
    REQUIRE(host1.mounts.size() == 1);
    REQUIRE(host1.mounts[0].root == "/var/www");
    REQUIRE(host1.mounts[0].location == "/");

    const auto it2 = config.hosts.find("server2.example.com");
    REQUIRE(it2 != config.hosts.end());
    const auto& host2 = it2->second;
    REQUIRE(host2.mounts.size() == 1);
    REQUIRE(host2.mounts[0].root == "/data");
    REQUIRE(host2.mounts[0].location == "/data");
}

TEST_CASE("host with bearer auth", "[ConfigReader]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [auth.jwt]
        jwt_secret = "my-super-secret-key"
        jwt_algorithm = "HS256"
        jwt_verify_exp = true

        [[hosts]]
        host = "example.com"

        [hosts.auth]
        type = "Bearer"

        [[hosts.mounts]]
        root = "/data"
        location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    REQUIRE(config.hosts.size() == 1);

    const auto it = config.hosts.find("example.com");
    REQUIRE(it != config.hosts.end());

    const auto& host = it->second;
    REQUIRE(host.auth.type == "Bearer");

    REQUIRE(config.jwt_config.secret == "my-super-secret-key");
    REQUIRE(config.jwt_config.algorithm == "HS256");
    REQUIRE(config.jwt_config.verify_exp);
}

TEST_CASE("host without auth", "[ConfigReader]") {
    static constexpr auto root = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"
        [[hosts.mounts]]
        root = "/data"
        location = "/"
    )");

    toml::table tbl = toml::parse(root);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    REQUIRE(config.hosts.size() == 1);

    const auto it = config.hosts.find("example.com");
    REQUIRE(it != config.hosts.end());

    const auto& host = it->second;
    REQUIRE(host.auth.type == "None");
}

TEST_CASE("parse toml file no port", "[ConfigReader]") {
    static constexpr auto root = std::string_view(R"(
        [server]
    )");

    toml::table tbl = toml::parse(root);
    REQUIRE_THROWS_AS(ConfigReader{}.readConfigFromTable(tbl),
                      std::runtime_error);
}

TEST_CASE("invalid port type", "[ConfigReader]") {
    static constexpr auto root = std::string_view(R"(
        [server]
        port = "8000"
    )");

    toml::table tbl = toml::parse(root);
    REQUIRE_THROWS_AS(ConfigReader{}.readConfigFromTable(tbl),
                      std::runtime_error);
}

TEST_CASE("default http limits", "[ConfigReader]") {
    static constexpr auto root = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"
        [[hosts.mounts]]
        root = "/"
        location = "/"
    )");

    toml::table tbl = toml::parse(root);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    REQUIRE(config.max_request_size == 1024 * 1024);
    REQUIRE(config.max_header_size == 8 * 1024);
}

TEST_CASE("missing hosts array", "[ConfigReader]") {
    static constexpr auto root = std::string_view(R"(
        [server]
        port = 8000
    )");

    toml::table tbl = toml::parse(root);
    ConfigReader reader;

    REQUIRE_THROWS_AS(reader.readConfigFromTable(tbl), std::runtime_error);
}

TEST_CASE("host without mounts", "[ConfigReader]") {
    static constexpr auto root = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"
    )");

    toml::table tbl = toml::parse(root);
    ConfigReader reader;

    REQUIRE_THROWS_AS(reader.readConfigFromTable(tbl), std::runtime_error);
}

TEST_CASE("read get request", "[RequestReader]") {
    std::string request_text =
        "GET /secret.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "Authorization: Basic am9objpwYXNzd29yZEpvaG4=\r\n"
        "User-Agent: curl/7.81.0\r\n"
        "Accept: */*\r\n"
        "\r\n";

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::COMPLETE);
    REQUIRE(result.request.has_value());

    const auto& request = result.request.value();
    REQUIRE(request.method == HttpMethod::GET);
    REQUIRE(request.path == "/secret.txt");
    REQUIRE(request.httpVersion == "HTTP/1.1");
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

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::COMPLETE);
    REQUIRE(result.request.has_value());

    const auto& request = result.request.value();
    REQUIRE(request.method == HttpMethod::POST);
    REQUIRE(request.path == "/test1.txt");
    REQUIRE(request.body ==
            "--------------------------983c17be7252655a\r\n"
            "Content-Disposition: form-data; name=\"file\"; "
            "filename=\"test1.txt\"\r\n"
            "Content-Type: text/plain\r\n"
            "\r\n"
            "test\r\n"
            "--------------------------983c17be7252655a--\r\n");
}

TEST_CASE("read delete request", "[RequestReader]") {
    std::string request_text =
        "DELETE /test1.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "User-Agent: curl/7.81.0\r\n"
        "Accept: */*\r\n"
        "\r\n";

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::COMPLETE);
    REQUIRE(result.request.has_value());

    const auto& request = result.request.value();
    REQUIRE(request.method == HttpMethod::DELETE);
    REQUIRE(request.path == "/test1.txt");
}

TEST_CASE("request is missing header separator", "[RequestReader]") {
    std::string request_text =
        "GET /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n";

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::KEEP_READING);
    REQUIRE_FALSE(result.request.has_value());
}

TEST_CASE("request has invalid start line", "[RequestReader]") {
    std::string request_text =
        "GET /test.txt\r\n"
        "Host: localhost:8080\r\n"
        "\r\n";

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::BAD_REQUEST);
}

TEST_CASE("request has unknown HTTP method", "[RequestReader]") {
    std::string request_text =
        "PUT /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "\r\n";

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::COMPLETE);
    REQUIRE(result.request.has_value());
    REQUIRE(result.request->method == HttpMethod::UNKNOWN);
}

TEST_CASE("Request with invalid Content-Length", "[RequestReader]") {
    std::string request_text =
        "POST /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "Content-Length: abc\r\n"
        "\r\n"
        "data";

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::BAD_REQUEST);
}

TEST_CASE("GET request split into two buffers", "[RequestReader]") {
    RequestReader reader;

    std::string part1 =
        "GET /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n";

    std::string part2 =
        "GET /test.txt HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "\r\n";

    auto response_1 = reader.read(part1);
    REQUIRE(response_1.status == ReadResultStatus::KEEP_READING);

    auto response_2 = reader.read(part2);
    REQUIRE(response_2.status == ReadResultStatus::COMPLETE);
    REQUIRE(response_2.request.has_value());
    REQUIRE(response_2.request->path == "/test.txt");
}

TEST_CASE("POST request body split into multiple buffers", "[RequestReader]") {
    RequestReader reader;

    std::string part1 = "POST /upload HTTP/";

    std::string part2 =
        "POST /upload HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Len";

    std::string part3 =
        "POST /upload HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 11\r\n"
        "\r\n"
        "hello world";

    REQUIRE(reader.read(part1).status == ReadResultStatus::KEEP_READING);

    REQUIRE(reader.read(part2).status == ReadResultStatus::KEEP_READING);

    auto result = reader.read(part3);

    REQUIRE(result.status == ReadResultStatus::COMPLETE);
    REQUIRE(result.request.has_value());
    REQUIRE(result.request->body == "hello world");
}

TEST_CASE("POST request body longer than content-length", "[RequestReader]") {
    std::string request_text =
        "POST /upload HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 5\r\n"
        "\r\n"
        "hello world";

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::COMPLETE);
    REQUIRE(result.request.has_value());

    const auto& request = result.request.value();
    REQUIRE(request.body == "hello");
}

TEST_CASE("POST request body shorter than content-length", "[RequestReader]") {
    std::string request_text =
        "POST /upload HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 20\r\n"
        "\r\n"
        "hello world";

    RequestReader reader;

    auto result = reader.read(request_text);

    REQUIRE(result.status == ReadResultStatus::KEEP_READING);
    REQUIRE_FALSE(result.request.has_value());
}

TEST_CASE("Write simple 200 OK", "[ResponseWriter]") {
    Response response;
    response.status = HttpStatusCode::OK;
    response.body = "Hello";

    ResponseWriter writer;
    auto raw = writer.write(response);

    std::string text(raw.begin(), raw.end());

    REQUIRE(text ==
            "HTTP/1.1 200 OK\r\n"
            "\r\n"
            "Hello");
}

TEST_CASE("Write response with headers", "[ResponseWriter]") {
    Response response;
    response.status = HttpStatusCode::NOT_FOUND;
    response.body = "Not found";
    response.headers["Content-Type"] = "text/plain";
    response.headers["Content-Length"] = "9";

    ResponseWriter writer;
    auto raw = writer.write(response);
    std::string text(raw.begin(), raw.end());

    REQUIRE(text.find("HTTP/1.1 404 Not Found\r\n") != std::string::npos);
    REQUIRE(text.find("Content-Type: text/plain\r\n") != std::string::npos);
    REQUIRE(text.find("Content-Length: 9\r\n") != std::string::npos);
    REQUIRE(text.find("\r\n\r\nNot found") != std::string::npos);
}

TEST_CASE("Write response without body", "[ResponseWriter]") {
    Response response;
    response.status = HttpStatusCode::OK;
    response.body = "";

    ResponseWriter writer;
    auto raw = writer.write(response);
    std::string text(raw.begin(), raw.end());

    REQUIRE(text ==
            "HTTP/1.1 200 OK\r\n"
            "\r\n");
}

TEST_CASE("Write 401 Unauthorized", "[ResponseWriter]") {
    Response response;
    response.status = HttpStatusCode::UNAUTHORIZED;
    response.body = "Unauthorized";

    ResponseWriter writer;
    auto raw = writer.write(response);
    std::string text(raw.begin(), raw.end());

    REQUIRE(text.find("HTTP/1.1 401 Unauthorized\r\n") != std::string::npos);
    REQUIRE(text.find("\r\n\r\nUnauthorized") != std::string::npos);
}

TEST_CASE("correct CRLF separation", "[ResponseWriter]") {
    Response response;
    response.status = HttpStatusCode::OK;
    response.body = "data";

    ResponseWriter writer;
    auto raw = writer.write(response);
    std::string text(raw.begin(), raw.end());

    REQUIRE(text.find("\r\n\r\n") != std::string::npos);
}

TEST_CASE("encode base64", "[Authenticator]") {
    std::string plain_text = "aladdin:opensesame";
    std::string encoded_text = Authenticator::base64_encode(plain_text);

    REQUIRE(encoded_text == "YWxhZGRpbjpvcGVuc2VzYW1l");
}

TEST_CASE("decode base64", "[Authenticator]") {
    std::string encoded_text = "YWxhZGRpbjpvcGVuc2VzYW1l";
    std::string decoded_text = Authenticator::base64_decode(encoded_text);

    REQUIRE(decoded_text == "aladdin:opensesame");
}

TEST_CASE("basic auth success", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"

          [hosts.auth]
          type = "Basic"
          user = "john"
          password = "secret"

          [[hosts.mounts]]
          root = "/"
          location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    const auto it = config.hosts.find("example.com");
    REQUIRE(it != config.hosts.end());

    const Auth& auth_config = it->second.auth;

    Authenticator authenticator(config);

    std::string credentials =
        auth_config.user + ":" + auth_config.password;

    std::string encoded_credentials =
        authenticator.base64_encode(credentials);

    Request request;
    request.headers["Host"] = "example.com";
    request.headers["Authorization"] = encoded_credentials;

    REQUIRE(authenticator.authenticate(request) == true);
}

TEST_CASE("basic auth missing authorization header", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"

          [hosts.auth]
          type = "Basic"
          user = "john"
          password = "secret"

          [[hosts.mounts]]
          root = "/"
          location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    Request request;
    request.headers["Host"] = "example.com";

    REQUIRE(auth.authenticate(request) == false);
}

TEST_CASE("basic auth wrong credentials", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"

          [hosts.auth]
          type = "Basic"
          user = "john"
          password = "secret"

          [[hosts.mounts]]
          root = "/"
          location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    Request request;
    request.headers["Host"] = "example.com";
    request.headers["Authorization"] = "jwlsgasAge==";

    REQUIRE(auth.authenticate(request) == false);
}

TEST_CASE("host without auth", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"

          [[hosts.mounts]]
          root = "/"
          location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    Request request;
    request.headers["Host"] = "example.com";

    REQUIRE(auth.authenticate(request) == true);
}

TEST_CASE("missing host header", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"

          [hosts.auth]
          type = "Basic"
          user = "john"
          password = "secret"

          [[hosts.mounts]]
          root = "/"
          location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    Request request;
    request.headers["Authorization"] = "pwjgTsBwlkW=";

    REQUIRE(auth.authenticate(request) == true);
}

TEST_CASE("bearer auth success", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [auth.jwt]
        jwt_secret = "test-secret"
        jwt_algorithm = "HS256"
        jwt_verify_exp = true

        [[hosts]]
        host = "example.com"

        [hosts.auth]
        type = "Bearer"

        [[hosts.mounts]]
        root = "/"
        location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    std::string token = Authenticator::generate_jwt("test-secret", 3600);

    Request request;
    request.headers["Host"] = "example.com";
    request.headers["Authorization"] = token;

    REQUIRE(auth.authenticate(request) == true);
}

TEST_CASE("bearer auth wrong signature", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [auth.jwt]
        jwt_secret = "test-secret"
        jwt_algorithm = "HS256"
        jwt_verify_exp = true

        [[hosts]]
        host = "example.com"

        [hosts.auth]
        type = "Bearer"

        [[hosts.mounts]]
        root = "/"
        location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    Request request;
    request.headers["Host"] = "example.com";
    request.headers["Authorization"] = "abc.def.ghi";

    REQUIRE(auth.authenticate(request) == false);
}

TEST_CASE("bearer auth expired token", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [auth.jwt]
        jwt_secret = "test-secret"
        jwt_algorithm = "HS256"
        jwt_verify_exp = true

        [[hosts]]
        host = "example.com"

        [hosts.auth]
        type = "Bearer"

        [[hosts.mounts]]
        root = "/"
        location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    std::string expired_token =
        Authenticator::generate_jwt("test-secret", -3600);

    Request request;
    request.headers["Host"] = "example.com";
    request.headers["Authorization"] = expired_token;

    REQUIRE(auth.authenticate(request) == false);
}

TEST_CASE("bearer auth missing header", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [auth.jwt]
        jwt_secret = "test-secret"
        jwt_algorithm = "HS256"
        jwt_verify_exp = true

        [[hosts]]
        host = "example.com"

        [hosts.auth]
        type = "Bearer"

        [[hosts.mounts]]
        root = "/"
        location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    Request request;
    request.headers["Host"] = "example.com";

    REQUIRE(auth.authenticate(request) == false);
}

TEST_CASE("bearer auth host without auth", "[Authenticator]") {
    static constexpr auto source = std::string_view(R"(
        [server]
        port = 8000

        [[hosts]]
        host = "example.com"

        [[hosts.mounts]]
        root = "/"
        location = "/"
    )");

    toml::table tbl = toml::parse(source);
    Config config = ConfigReader{}.readConfigFromTable(tbl);

    Authenticator auth(config);

    Request request;
    request.headers["Host"] = "example.com";

    REQUIRE(auth.authenticate(request) == true);
}

}  // namespace myhttp
