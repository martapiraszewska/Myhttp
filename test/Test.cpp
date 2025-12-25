#include <catch2/catch_test_macros.hpp>
#include "../lib/include/myhttp/ConfigReader.h"

using namespace std::string_view_literals;
  
TEST_CASE("Parsing file", "[parse]") {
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

TEST_CASE("Parsing file", "[parse file no clients]") {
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

TEST_CASE("Parsing file", "[parse file no hosts]") {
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

TEST_CASE("Parsing file", "[parse file no port]") {
    static constexpr auto source = R"(
        [server]
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    REQUIRE_THROWS_AS(config_reader.readConfigFromTable(tbl), std::runtime_error);
}

TEST_CASE("Parsing file", "[parse file incorrect port type]") {
    static constexpr auto source = R"(
        [server]
        port = "8000"
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    REQUIRE_THROWS_AS(config_reader.readConfigFromTable(tbl), std::runtime_error);
}


TEST_CASE("Parsing file", "[parse file default max request size]") {
    static constexpr auto source = R"(
        [server]
        port = 8000
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    myhttp::Config config = config_reader.readConfigFromTable(tbl);
    REQUIRE(config.max_request_size == 1024 * 1024);
}

TEST_CASE("Parsing file", "[parse file default max header size]") {
    static constexpr auto source = R"(
        [server]
        port = 8000
    )"sv;
    toml::table tbl = toml::parse(source);
    ConfigReader config_reader = ConfigReader();
    myhttp::Config config = config_reader.readConfigFromTable(tbl);
    REQUIRE(config.max_header_size == 8 * 1024);
}